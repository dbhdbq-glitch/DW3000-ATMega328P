/*
 * simple_rx.c
 *
 */ 

#include "simple_rx.h"
#include "main.h"
#include "config_options.h"
#include <stdio.h>
#include <math.h> // Cần cho hàm sqrt() và log10()
#include <string.h>

// Định nghĩa độ dài vùng nhớ Accumulator cần đọc.
// Với Preamble 64 hoặc 128, vùng quan trọng thường nằm trong khoảng 800-1000 mẫu đầu tiên.
// Đọc quá nhiều sẽ làm chậm quá trình nhận gói tin tiếp theo.
#define ACCUM_READ_LEN  1016 

// Hàm hỗ trợ đọc và in CIR
void read_and_print_cir(void)
{
    uint8_t buffer[7]; // 6 byte dữ liệu + 1 byte dummy đầu tiên theo quy định của DW3000
    int32_t real = 0;
    int32_t imag = 0;
    float amp = 0.0;
    float db = 0.0;
    char msg[64];

    UART_puts("--- START CIR DATA ---\r\n");
    UART_puts("Index,Magnitude_dB\r\n");

    // Đọc từng mẫu một để tiết kiệm RAM cho ATmega328p
    for(int i = 0; i < ACCUM_READ_LEN; i++)
    {
        // DW3000: Mỗi mẫu phức gồm 6 byte (3 byte thực, 3 byte ảo).
        // Hàm dwt_readaccdata yêu cầu độ dài đọc + 1 byte dummy ở đầu.
        // offset = i * 6 (vì mỗi mẫu 6 byte)
        // Lưu ý: dwt_readaccdata trong API DW3000 có thể đã xử lý dummy byte bên trong tùy implementation,
        // nhưng theo tài liệu deca_device_api.h:
        // "Do độ trễ truy cập bộ nhớ trong... octet (byte) đầu tiên xuất ra là một octet rác (dummy)."
        
        // Đọc 6 byte dữ liệu tại vị trí mẫu thứ i
        // Ta cần đọc 7 byte vào buffer, byte đầu tiên (buffer[0]) là rác.
        dwt_readaccdata(buffer, 7, i * 6); 

        // Ghép 3 byte thành số nguyên 18-bit cho phần Thực (Real) - Little Endian
        // buffer[1] là LSB, buffer[3] là MSB của phần Real
        real = (int32_t)buffer[1] | ((int32_t)buffer[2] << 8) | ((int32_t)buffer[3] << 16);
        // Xử lý dấu (Sign extension) cho số 18-bit
        real &= 0x03FFFF; // Giữ lại 18 bit thấp
        if (real & 0x020000) // Nếu bit thứ 17 (bit dấu) là 1
        {
            real |= 0xFFFC0000; // Mở rộng dấu thành số âm 32-bit
        }

        // Ghép 3 byte thành số nguyên 18-bit cho phần Ảo (Imaginary) - Little Endian
        // buffer[4] là LSB, buffer[6] là MSB của phần Imag
        imag = (int32_t)buffer[4] | ((int32_t)buffer[5] << 8) | ((int32_t)buffer[6] << 16);
        // Xử lý dấu
        imag &= 0x03FFFF;
        if (imag & 0x020000)
        {
            imag |= 0xFFFC0000;
        }

        // Tính biên độ: Magnitude = sqrt(Real^2 + Imag^2)
        amp = sqrt((float)(real * real + imag * imag));

        // Tính dB: dB = 20 * log10(Magnitude)
        // Tránh log(0)
        if (amp > 0) {
            db = 20.0 * log10(amp);
        } else {
            db = -100; // Giá trị sàn nếu biên độ bằng 0
        }

        // In ra Serial theo định dạng CSV: Index, dB
        // Sử dụng sprintf để format số float (lưu ý cấu hình linker để hỗ trợ float printf nếu cần)
        // Nếu ATmega không hỗ trợ in float tốt, có thể ép kiểu về (int)db.
        sprintf(msg, "%d,%d\r\n", i, (int)db); 
        UART_puts(msg);
    }

    UART_puts("--- END CIR DATA ---\r\n");
}

int simple_rx(void)
{
	/* Cấu hình giao tiếp mặc định. Sử dụng chế độ DW không bật STS mặc định. */
	static dwt_config_t config = {
		5,               /* Số kênh (Channel number). */
		DWT_PLEN_128,    /* Độ dài preamble (tiền tố). Chỉ dùng trong quá trình phát (TX). */
		DWT_PAC8,        /* Kích thước khối thu thập preamble (PAC). Chỉ dùng trong quá trình nhận (RX). */
		9,               /* Mã preamble phát. Chỉ dùng trong TX. */
		9,               /* Mã preamble nhận. Chỉ dùng trong RX. */
		1,               /* 0 để dùng SFD 8 ký hiệu chuẩn, 1 cho 8 ký hiệu không chuẩn, 2 cho 16 ký hiệu không chuẩn và 3 cho loại SFD 4z 8 ký hiệu */
		DWT_BR_6M8,      /* Tốc độ dữ liệu. */
		DWT_PHRMODE_STD, /* Chế độ PHY header. */
		DWT_PHRRATE_STD, /* Tốc độ PHY header. */
		(128 + 1 + 8 - 8),   /* Thời gian chờ SFD (độ dài preamble + 1 + độ dài SFD - kích thước PAC). Chỉ dùng trong RX. */
		DWT_STS_MODE_OFF, /* Vô hiệu hóa STS */
		DWT_STS_LEN_64,  /* Độ dài STS, xem các giá trị cho phép trong Enum dwt_sts_lengths_e */
		DWT_PDOA_M0      /* Tắt chế độ PDOA */
	};

	/* Bộ đệm để lưu trữ khung tin nhận được. Xem LƯU Ý 1 bên dưới. */
	static uint8_t rx_buffer[FRAME_LEN_MAX];
    /* Lưu bản sao trạng thái thanh ghi status tại đây để tham khảo và kiểm tra tại các điểm dừng gỡ lỗi (debug breakpoint). */
    uint32_t status_reg;
    /* Lưu bản sao độ dài của khung tin nhận được (nếu hợp lệ) để kiểm tra tại điểm dừng gỡ lỗi. */
    uint16_t frame_len;	
	
	port_set_dw_ic_spi_slowrate();
	dwt_softreset(); // Thực hiện reset mềm bằng SPI do board mạch không có đường tín hiệu RSTn
	
	sleepms(2); // Thời gian cần thiết để DW3000 khởi động (chuyển từ INIT_RC sang IDLE_RC, hoặc có thể đợi sự kiện SPIRDY)
	
	while (!dwt_checkidlerc()) // Cần đảm bảo IC DW ở trạng thái IDLE_RC trước khi tiếp tục
	{
		UART_puts("IDLE FAILED\r\n");
		return 0;
	}

	if (dwt_initialise(DWT_DW_INIT) == DWT_ERROR)
	{
		UART_puts("INIT FAILED\r\n");
		return 0;
	}
	
	// Bật đèn LED ở đây để gỡ lỗi, sao cho với mỗi lần truyền (TX), đèn LED D1 sẽ nhấp nháy trên board đỏ eval-shield DW3000.
	dwt_setleds(DWT_LEDS_ENABLE | DWT_LEDS_INIT_BLINK);

	// Cấu hình IC DW. Xem LƯU Ý 5 bên dưới.
	if(dwt_configure(&config_options)) // Nếu dwt_configure trả về DWT_ERROR, tức là hiệu chuẩn PLL hoặc RX thất bại, vi điều khiển (host) nên reset lại thiết bị.
	{
		UART_puts("CONFIG FAILED\r\n");
		return 0;
	}
	
	port_set_dw_ic_spi_fastrate();
	
	UART_puts("CONGRATS!!! Config and Init functions complete with no errors!\r\n");
	UART_puts("Starting main loop..\r\n");
		
	// Vòng lặp vô hạn xử lý việc nhận khung tin liên tục.
    while (1)
    {
	    /* Xóa bộ đệm RX cục bộ */
	    memset(rx_buffer,0,sizeof(rx_buffer));

	    /* Kích hoạt quá trình nhận ngay lập tức. Xem LƯU Ý 2 bên dưới. */
	    dwt_rxenable(DWT_START_RX_IMMEDIATE);

	    /* Thăm dò (Poll) cho đến khi một khung tin được nhận thành công hoặc xảy ra lỗi/quá thời gian. */
	    while (!((status_reg = dwt_read32bitreg(SYS_STATUS_ID)) & (SYS_STATUS_RXFCG_BIT_MASK | SYS_STATUS_ALL_RX_ERR )))
	    { };

	    if (status_reg & SYS_STATUS_RXFCG_BIT_MASK)
	    {
		    dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_RXFCG_BIT_MASK);
		    UART_puts("FRAME RECEIVED\r\n");
		    read_and_print_cir(); // Gọi hàm đọc CIR của bạn
		    static int count = 0; if (++count >= 1) while(1);
	    }
	    // Nếu BỊ LỖI (RX_ERR)
	    else
	    {
		    // In ra màn hình để biết có sóng tới nhưng bị lỗi
		    UART_puts("RX ERROR! Preamble/CRC failed.\r\n");

		    // Xóa cờ lỗi để hệ thống không bị kẹt
		    dwt_write32bitreg(SYS_STATUS_ID, SYS_STATUS_ALL_RX_ERR);
	    }
    }
}