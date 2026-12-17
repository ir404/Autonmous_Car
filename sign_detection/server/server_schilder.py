#  Traffic Sign Detection – Local Server (Laptop)
#
#  Folder on the laptop:
#     server_schilder.py
#     best.pt              <- from Drive: training/schilder_v1/weights/best.pt
#
#  Install (once):           pip install ultralytics flask
#  Run:                      python server_schilder.py
#
#  The ESP32-CAM sends a JPEG to  http://<Laptop-IP>:5000/predict
#  Response: {"result": "sign_stop", "score": "87.3%"}
#            result = sign name | "no_sign" | "checking" (not stable yet)


from flask import Flask, request, jsonify
from ultralytics import YOLO
from collections import deque
from threading import Thread, Lock
import numpy as np
import cv2
import os

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
MODEL_PATH = os.path.join(SCRIPT_DIR, "best.pt")

# SETTINGS
CONFIDENCE    = 0.50   # Minimum confidence required for a sign detection to count
IMG_SIZE      = 640    # Same image size as used during training
STABLE_FRAMES = 3      # Consecutive matching frames required before reporting a sign
# 

if not os.path.exists(MODEL_PATH):
    raise FileNotFoundError(f"best.pt not found at:\n{MODEL_PATH}\n"
                            f"Please place best.pt in the same folder as this script.")

model = YOLO(MODEL_PATH)
NAMES = model.names
model_lock = Lock()

app = Flask(__name__)
verlauf = deque(maxlen=STABLE_FRAMES)
latest_display = None


def erkenne(img_bgr):
    """Most confident sign in the image -> (name, score, result)"""
    with model_lock:
        r = model.predict(img_bgr, imgsz=IMG_SIZE, conf=CONFIDENCE, verbose=False)[0]
    if len(r.boxes) == 0:
        return "no_sign", 0.0, r
    i = int(r.boxes.conf.argmax())
    return NAMES[int(r.boxes.cls[i])], float(r.boxes.conf[i]), r


def stabil(label):
    """Only report once STABLE_FRAMES consecutive images show the same result"""
    verlauf.append(label)
    if len(verlauf) == STABLE_FRAMES and len(set(verlauf)) == 1:
        return label
    return "checking"


@app.route("/predict", methods=["POST"])
def predict():
    global latest_display

    img = cv2.imdecode(np.frombuffer(request.data, dtype=np.uint8), cv2.IMREAD_COLOR)
    if img is None:
        return jsonify({"error": "Image could not be decoded"}), 400

    roh, score, r = erkenne(img)
    result = stabil(roh)
    score_pct = round(score * 100, 1)

    # Live image: bounding boxes + result in the top-left corner
    anzeige = r.plot()
    cv2.putText(anzeige, f"{result.upper()} ({score_pct}%)", (10, 30),
                cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 255), 2)
    latest_display = anzeige

    print(f"Detected: {roh:20s} {score_pct:5.1f}%   ->  reported: {result}")
    return jsonify({"result": result, "score": f"{score_pct}%"})


if __name__ == "__main__":
    print("=" * 52)
    print("  Traffic Sign Detection - Local Server")
    print(f"  Model           : {MODEL_PATH}")
    print(f"  Classes         : {', '.join(NAMES.values())}")
    print(f"  Min. Confidence : {int(CONFIDENCE * 100)}%")
    print(f"  Stable Frames   : {STABLE_FRAMES}")
    print("  Server          : http://0.0.0.0:5000/predict")
    print("  Press ESC in window -> Stop server")
    print("=" * 52)

    # Run server in the background, display window in the main thread (also works on macOS)
    Thread(target=lambda: app.run(host="0.0.0.0", port=5000, threaded=True), daemon=True).start()

    while True:
        if latest_display is not None:
            cv2.imshow("Traffic Sign Detection - Live", latest_display)
        if cv2.waitKey(30) & 0xFF == 27:
            break
    cv2.destroyAllWindows()
