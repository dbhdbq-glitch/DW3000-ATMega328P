% Xóa toàn bộ biến, đóng đồ thị cũ và xóa màn hình lệnh
clear; close all; clc;
disp('Đang đọc dữ liệu từ các file CSV...');
warning('off', 'MATLAB:readmatrix:EmptyFile');

% 1. Đọc dữ liệu
try
    data_los_d1 = readmatrix('cir_los_d1.csv');
    data_los_d2 = readmatrix('cir_los_d2.csv');
    data_nlos_d1 = readmatrix('cir_nlos_d1.csv');
    data_nlos_d2 = readmatrix('cir_nlos_d2.csv');
catch ME
    error('Không tìm thấy file CSV. Kiểm tra lại tên file!');
end

% 2. Lấy dữ liệu X, Y
[x_los_d1, y_los_d1] = get_xy(data_los_d1, 'cir_los_d1.csv');
[x_los_d2, y_los_d2] = get_xy(data_los_d2, 'cir_los_d2.csv');
[x_nlos_d1, y_nlos_d1] = get_xy(data_nlos_d1, 'cir_nlos_d1.csv');
[x_nlos_d2, y_nlos_d2] = get_xy(data_nlos_d2, 'cir_nlos_d2.csv');

% -----------------------------------------------------------
% FIGURE 1: Ảnh hưởng của Khoảng cách (LOS D1 vs LOS D2)
% -----------------------------------------------------------
figure('Name', 'Figure 1: Khoảng cách (LOS D1 vs D2)', 'Position', [100, 300, 700, 400]);
hold on; grid on;
if ~isempty(x_los_d1), plot(x_los_d1, y_los_d1, 'b-', 'LineWidth', 2, 'DisplayName', 'LOS - Gần (D1)'); end
if ~isempty(x_los_d2), plot(x_los_d2, y_los_d2, 'r-', 'LineWidth', 2, 'DisplayName', 'LOS - Xa (D2)'); end
title('1. Ảnh hưởng của Khoảng cách (Không vật cản)', 'FontSize', 12, 'FontWeight', 'bold');
xlabel('Chỉ số Mẫu - Index', 'FontSize', 11);
ylabel('Biên độ');
legend('Location', 'northeast');
xlim([100 350]); % Giới hạn trục X để zoom vào First Path
ax = gca; ax.GridLineStyle = ':'; ax.GridAlpha = 0.7;
hold off;

% -----------------------------------------------------------
% FIGURE 2: Ảnh hưởng của Vật cản ở cự ly D1 (LOS D1 vs NLOS D1)
% -----------------------------------------------------------
figure('Name', 'Figure 2: Vật cản (LOS vs NLOS ở D1)', 'Position', [150, 250, 700, 400]);
hold on; grid on;
if ~isempty(x_los_d1), plot(x_los_d1, y_los_d1, 'b-', 'LineWidth', 2, 'DisplayName', 'LOS - Gần (D1)'); end
if ~isempty(x_nlos_d1), plot(x_nlos_d1, y_nlos_d1, 'r-', 'LineWidth', 2, 'DisplayName', 'NLOS - Gần (D1)'); end
title('2. Ảnh hưởng của Vật cản (Tại cự ly D1)', 'FontSize', 12, 'FontWeight', 'bold');
xlabel('Chỉ số Mẫu - Index', 'FontSize', 11);
ylabel('Biên độ');
legend('Location', 'northeast');
xlim([100 350]); % Giới hạn trục X
ax = gca; ax.GridLineStyle = ':'; ax.GridAlpha = 0.7;
hold off;

% -----------------------------------------------------------
% FIGURE 3: Tác động kép - Vừa có vật cản vừa thay đổi cự ly
% -----------------------------------------------------------
figure('Name', 'Figure 3: Tác động kép (NLOS D1 vs D2)', 'Position', [200, 200, 700, 400]);
hold on; grid on;
if ~isempty(x_nlos_d1), plot(x_nlos_d1, y_nlos_d1, 'b-', 'LineWidth', 2, 'DisplayName', 'NLOS - (D1)'); end
if ~isempty(x_nlos_d2), plot(x_nlos_d2, y_nlos_d2, 'r-', 'LineWidth', 2, 'DisplayName', 'NLOS - (D2)'); end
title('3. Ảnh hưởng của Khoảng cách qua Vật cản (NLOS D1 vs NLOS D2)', 'FontSize', 12, 'FontWeight', 'bold');
xlabel('Chỉ số Mẫu - Index', 'FontSize', 11);
ylabel('Biên độ');
legend('Location', 'northeast');
xlim([100 350]); % Giới hạn trục X
ax = gca; ax.GridLineStyle = ':'; ax.GridAlpha = 0.7;
hold off;

% -----------------------------------------------------------
% FIGURE 4: Ảnh hưởng của Vật cản ở cự ly D2 (LOS D2 vs NLOS D2)
% -----------------------------------------------------------
figure('Name', 'Figure 4: Vật cản (LOS vs NLOS ở D2)', 'Position', [250, 150, 700, 400]);
hold on; grid on;
if ~isempty(x_los_d2), plot(x_los_d2, y_los_d2, 'b-', 'LineWidth', 2, 'DisplayName', 'LOS - Xa (D2)'); end
if ~isempty(x_nlos_d2), plot(x_nlos_d2, y_nlos_d2, 'r-', 'LineWidth', 2, 'DisplayName', 'NLOS - Xa (D2)'); end
title('4. Ảnh hưởng của Vật cản (Tại cự ly D2)', 'FontSize', 12, 'FontWeight', 'bold');
xlabel('Chỉ số Mẫu - Index', 'FontSize', 11);
ylabel('Biên độ');
legend('Location', 'northeast');
xlim([100 350 ]); % Giới hạn trục X
ax = gca; ax.GridLineStyle = ':'; ax.GridAlpha = 0.7;
hold off;

disp('Vẽ 4 cửa sổ Figure (đã zoom vào dải 100-350) hoàn tất!');

% ===========================================================
% HÀM HỖ TRỢ (BẮT BUỘC ĐẶT Ở CUỐI FILE SCRIPT)
% ===========================================================
function [x, y] = get_xy(data, ten_file)
    if isempty(data)
        warning('File %s đang trống!', ten_file);
        x = []; y = []; return;
    end
    if size(data, 1) == 1 && size(data, 2) > 1, data = data'; end
    if size(data, 2) >= 2
        x = data(:, 1); y = data(:, 2);
    else
        x = (0:(length(data)-1))'; y = data(:, 1);
    end
end