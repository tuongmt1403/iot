import cv2
import requests
from flask import Flask, render_template, Response, jsonify
import datetime
import time

app = Flask(__name__)

# --- CẤU HÌNH ---
ESP32_IP = "192.168.1.191"
# Thử cổng :81 nếu không thấy hình
URL = f"http://{ESP32_IP}:81/stream" 
TELEGRAM_TOKEN = "YOUR_BOT_TOKEN"
CHAT_ID = "YOUR_CHAT_ID"

camera_active = True
history = []
last_notify_time = 0

def send_telegram(message):
    try:
        url = f"https://api.telegram.org/bot{TELEGRAM_TOKEN}/sendMessage"
        params = {"chat_id": CHAT_ID, "text": message}
        requests.get(url, params=params, timeout=3)
    except:
        print("Lỗi gửi Telegram")

def generate_frames():
    global camera_active, last_notify_time
    face_cascade = cv2.CascadeClassifier(cv2.data.haarcascades + 'haarcascade_frontalface_default.xml')
    
    while True:
        if not camera_active:
            time.sleep(1)
            continue
            
        cap = cv2.VideoCapture(URL)
        if not cap.isOpened():
            time.sleep(2)
            continue

        while camera_active:
            success, frame = cap.read()
            if not success:
                break

            # Nhận diện cơ bản
            gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
            faces = face_cascade.detectMultiScale(gray, 1.3, 5)

            if len(faces) > 0:
                now_ts = time.time()
                if now_ts - last_notify_time > 15: # 15 giây báo 1 lần
                    now_str = datetime.datetime.now().strftime("%H:%M:%S")
                    msg = f"🔔 Phát hiện người lúc {now_str}"
                    history.insert(0, msg)
                    send_telegram(msg)
                    last_notify_time = now_ts

            # Nén ảnh để truyền qua mạng nhanh hơn cho điện thoại
            ret, buffer = cv2.imencode('.jpg', frame, [cv2.IMWRITE_JPEG_QUALITY, 80])
            frame_bytes = buffer.tobytes()
            yield (b'--frame\r\n'
                   b'Content-Type: image/jpeg\r\n\r\n' + frame_bytes + b' \r\n')
        
        cap.release()

@app.route('/')
def index():
    return render_template('index.html')

@app.route('/video_feed')
def video_feed():
    return Response(generate_frames(), mimetype='multipart/x-mixed-replace; boundary=frame')

@app.route('/toggle_cam/<status>')
def toggle_cam(status):
    global camera_active
    camera_active = (status == 'on')
    return jsonify(success=True)

@app.route('/get_history')
def get_history():
    return jsonify(history=history[:10]) # Trả về 10 sự kiện gần nhất

if __name__ == '__main__':
    # Chạy ở host 0.0.0.0 để điện thoại trong cùng Wifi có thể truy cập
    app.run(host='0.0.0.0', port=5000, debug=False, threaded=True)