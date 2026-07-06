import os
import webbrowser

# 1. Bảng dữ liệu có sẵn (Đã tính toán các mốc mỗi giờ, không cần tính lại)
labels = ["06:00", "07:00", "08:00", "09:00", "10:00", "11:00", "12:00",
          "13:00", "14:00", "15:00", "16:00", "17:00", "18:00"]

pwm_W = [48, 81, 118, 137, 144, 152, 160, 152, 144, 130, 99, 60, 40]
pwm_R = [21, 4, 0, 0, 0, 0, 0, 0, 0, 0, 1, 9, 200]
pwm_B = [24, 32, 37, 39, 39, 40, 40, 40, 39, 38, 35, 28, 20]

# 2. Tạo mã HTML nhúng thư viện vẽ đồ thị web (Chart.js)
html_content = f"""
<!DOCTYPE html>
<html lang="vi">
<head>
    <meta charset="UTF-8">
    <title>Đồ thị PWM - Đồ án</title>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
    <style>
        body {{ font-family: Arial, sans-serif; text-align: center; margin-top: 50px; }}
        .chart-container {{ width: 80%; margin: auto; }}
    </style>
</head>
<body>
    <h2>Đồ thị biến thiên tỷ lệ PWM theo thời gian</h2>
    <div class="chart-container">
        <canvas id="pwmChart"></canvas>
    </div>

    <script>
        const ctx = document.getElementById('pwmChart').getContext('2d');
        const pwmChart = new Chart(ctx, {{
            type: 'line',
            data: {{
                labels: {labels},
                datasets: [
                    {{
                        label: 'Kênh Trắng (W)',
                        data: {pwm_W},
                        borderColor: 'gray',
                        backgroundColor: 'rgba(128, 128, 128, 0.1)',
                        borderWidth: 3,
                        borderDash: [5, 5], // Nét đứt cho màu trắng dễ nhìn
                        tension: 0.4
                    }},
                    {{
                        label: 'Kênh Đỏ (R)',
                        data: {pwm_R},
                        borderColor: 'red',
                        backgroundColor: 'rgba(255, 0, 0, 0.1)',
                        borderWidth: 3,
                        tension: 0.4
                    }},
                    {{
                        label: 'Kênh Xanh Lam (B)',
                        data: {pwm_B},
                        borderColor: 'blue',
                        backgroundColor: 'rgba(0, 0, 255, 0.1)',
                        borderWidth: 3,
                        tension: 0.4
                    }}
                ]
            }},
            options: {{
                responsive: true,
                scales: {{
                    y: {{
                        beginAtZero: true,
                        max: 210,
                        title: {{ display: true, text: 'Giá trị xung PWM (0 - 200)', font: {{ size: 14 }} }}
                    }},
                    x: {{
                        title: {{ display: true, text: 'Thời gian trong ngày', font: {{ size: 14 }} }}
                    }}
                }},
                plugins: {{
                    legend: {{ position: 'top', labels: {{ font: {{ size: 14 }} }} }}
                }}
            }}
        }});
    </script>
</body>
</html>
"""

# 3. Ghi ra file HTML và tự động mở lên
file_name = "do_thi_pwm.html"
with open(file_name, "w", encoding="utf-8") as file:
    file.write(html_content)

# Lấy đường dẫn tuyệt đối và mở trên trình duyệt mặc định
file_path = os.path.realpath(file_name)
webbrowser.open('file://' + file_path)

print("Đã tạo file HTML và mở trên trình duyệt thành công!")