# Development Timeline

This document tracks our team's weekly progress, hardware learnings, and software milestones during the SmartDrive project. Sessions are held every Thursday.

### Session 1: 15 October 2026 - Hardware Fundamentals
-   **Introduction:** Received the project overview and goals.
-   **Drivetrain Basics:** Learned about TT motors and why they are necessary for providing torque to the wheels.
-   **Microcontroller:** Explored the ESP32 development board and its various pinouts (GPIO, PWM capabilities, etc.).
-   **Power Management:** Discussed the motor driver's role in protecting the microcontroller and providing sufficient current to the motors.
-   **Power Supply:** Examined the two 3.7V batteries and learned how they are wired together to supply the required voltage for the car's electronics.

### Session 2: 22 October 2026 - Assembly & Basic Movement
-   **Hardware Assembly:** Received the 3D-printed chassis. Assembled the ESP32 board, batteries, power switch, motor driver, TT motors, and rear wheels onto the frame.
-   **Motor Programming:** Wrote our first C++ code to drive the TT motors forward and backward.
-   **Steering Logic:** Learned the principles of servo motors and Pulse Width Modulation (PWM). Programmed a basic test sequence for the front-wheel steering.
-   **Sensors:** Received an introduction to the Ultrasonic sensor (HC-SR04) and the physics of how it calculates distance. 
-   *Note: Ultrasonic sensor physical connection and code implementation are pending.*

### Session 3: 29 October 2026 - IoT & Cloud Integration
-   **Steering Fixes:** Debugged and successfully finalised the steering code to work cleanly alongside the motor controls.
-   **Wi-Fi Integration:** Learned how to utilize the ESP32's onboard Wi-Fi module for remote telemetry.
-   **Blynk Server Setup:** Created a project on the Blynk IoT server, generated our auth tokens, and configured our virtual datastreams.
-   **Mobile Interface:** Built a basic User Interface in the Blynk mobile app (buttons for forward/reverse, a switch for power, and a slider for speed). 
-   **Milestone:** Successfully connected the car to the mobile app hotspot and remote-controlled the steering and drive motors over the cloud!

### Session 4: 05 November 2026 - Advanced Control & Modular Diagnostics
-   **Code Architecture & State Management:** Refactored Blynk datastream variables using the `_DS` suffix for consistency. Added a dedicated Auto/Manual mode toggle switch (`autoMode_DS` on V6) with safety stops to isolate control loops.
-   **Joystick Control & Deadzones:** Integrated Blynk joystick inputs (X/Y axes) to drive dynamic motor speed and front-wheel steering angle (45° to 135°), establishing a central X-axis deadzone (450–550) to keep steering straight when idle.
-   **Steering Smoothing:** Implemented a slew rate limiter (`STEERING_STEP`) inside the main loop to incrementally step the servo angle, eliminating physical wheel jitter.
-   **Hardware Preparation:** Defined `SWEEP_SERVO_PIN` (GPIO 4) and initialised the `sweepServo` object in setup to prepare for the upcoming sensor radar integration (next session).
-   **Isolated Diagnostic Suite:** Created a structured diagnostic directory with standalone test sketches for individual component verification:
    - [Isolated Steering Test](diagnostics/steering_test/steering_test.ino)
    - [Standalone Ultrasonic Test](diagnostics/ultrasonic_sensor_test/ultrasonic_sensor_test.ino)
    - [Obstacle Auto-Stop Test](diagnostics/obstacle_stop_test/obstacle_stop_test.ino)
    - [Radar Sweep & Autonomous Steering Test](diagnostics/radar_steering_test/radar_steering_test.ino)
    - [Blynk Joystick Teleoperation Test](diagnostics/joystick_test/joystick_test.ino)

### Session 5: 12 November 2026 - Radar Hardware Mounting & Autonomous Integration
-   **Repository Restructuring:** Renamed the main firmware sketch from `car_wip` to `main_controller/main_controller.ino` and added standardised project header documentation.
-   **Radar Servo Mounting & Calibration:** Mounted the second SG90 micro servo onto the chassis with the HC-SR04 ultrasonic sensor attached (wired to 5V power, common GND, and GPIO 4). Verified mechanical horn centring at `90°` and confirmed matching left/right steering and sweep polarity.
-   **Stop-and-Scan Avoidance Logic:** Evolved [Radar Sweep & Autonomous Steering Test](diagnostics/radar_steering_test/radar_steering_test.ino) from continuous sweeping to a stop-and-scan routine—polling straight ahead while driving at a controlled autonomous PWM speed (`140`), halting within `20 cm`, scanning for the widest gap, and re-centring before resuming.
-   **Reflection & Stall Mitigation:** Identified specular ultrasonic reflections at extreme sweep angles and physical turning-radius limits near walls. Bounded the autonomous sweep and steering arc to `±30°` (`60°` to `120°` in `10°` steps), clamped sensor timeouts, and implemented scan-memory stall detection (`prevDistances[]` with a `3.0 cm` margin), a `6.0 cm` minimum corner clearance threshold, and counter-steered reverse recovery to swing the nose clear of obstacles.
-   **Master Firmware Integration:** Integrated the autonomous navigation pipeline into `main_controller.ino` with non-blocking `waitWithBlynk()` delays so cloud telemetry remains active and manual override (`V0`/`V6`) responds immediately mid-manoeuvre. Refactored `loop()` into dedicated `runAutonomousMode()` and `runManualMode()` functions and removed debug `Serial` overhead for untethered floor testing.

### Session 6: 19 November 2026 - Floor Testing & Autonomous Code Deep Dive
-   **Untethered Floor Testing:** Conducted live floor trials of `main_controller.ino` to test the vehicle's autonomous mode (`autoMode_DS`) under real-world driving conditions.
-   **Autonomous Behaviour Verification:** Evaluated the stop-and-scan obstacle avoidance pipeline, bounded `60°–120°` radar sweeps, counter-steered reverse recovery, and immediate Blynk manual override during live runs.
-   **Code & Mechanism Deep Dive:** Reviewed the autonomous navigation firmware and [Autonomous Navigation Architecture](AUTONOMOUS_MODE.md) in detail as a team—breaking down HC-SR04 microsecond time-of-flight sensing (`getDistanceCM()`), non-blocking `waitWithBlynk()` polling, scan-memory stall detection (`isStalled()`), and guarded turn clearance pulses.

### Session 7: 26 November 2026 - AI Vision Kickoff, Dataset Capture & Labelling
-   **AI Integration Introduction:** The instructor introduced how AI-powered traffic sign recognition will be integrated into the SmartDrive vehicle, outlining the camera-to-laptop inference workflow.
-   **Camera Module & Starter Code:** Received the ESP32-CAM hardware module along with an Arduino folder containing the camera firmware code.
-   **Sign Dataset Collection:** Captured training photos of the seven prepared road signs (`sign_stop`, `sign_limit_ten`, `sign_limit_none`, `sign_no_entry`, `sign_construction`, `sign_keep_left`, and `sign_keep_right`), collecting approximately 200 captures per sign with the workload split across all course participants. All captured images were uploaded to a shared Google Drive folder.
-   **Image Labelling:** Agreed on standardised label names for each of the seven signs so every participant used identical class names, then started annotating bounding boxes for the collected dataset in YOLO format using [makesense.ai](https://www.makesense.ai/).

### Session 8: 03 December 2026 - YOLO Training in Google Colab & Model Results
-   **End-to-End Detection Architecture:** Reviewed the full two-phase workflow documented in [Traffic Sign Detection with YOLO – Guide](Traffic%20Sign%20Detection%20with%20YOLO%20%E2%80%93%20Guide%2003.12.2026%20Final%20includes%20Results%20(1).pdf): offline training in Google Colab to produce `best.pt`, and live runtime inference where `ESP32CAM_Schilder.ino` streams VGA JPEG frames over Wi-Fi (`HTTP POST` to `/predict`) to a Flask/OpenCV/Ultralytics laptop server (`server_schilder.py`) with a 3-frame stability filter (`STABLE_FRAMES = 3`, `CONFIDENCE = 0.50`).
-   **Dataset Merging & Validation (`colab_1_zusammenfuehren.py`):** Studied how raw images and YOLO `.txt` labels from Google Drive are validated, deduplicated via MD5 content hashes, cleaned of overlapping duplicate annotations (`IoU ≥ 0.60`), mapped to class IDs by folder name, and split 80/20 per class (`SEED = 42`) into `dataset.zip` with `data.yaml`.
-   **YOLOv8n Training Deep Dive (`colab_2_trainieren.py`):** Walked through transfer learning with `yolov8n.pt` (nano, ~3.1M parameters) on a Google Colab Tesla T4 GPU (`epochs=100`, `imgsz=640`, `batch=16`, `patience=20`, and `fliplr=0.0` to prevent horizontal mirroring from confusing `sign_keep_left` with `sign_keep_right`). Reviewed how `data.yaml` is rewritten for fast local Colab storage and how to interpret training metrics (`box_loss`, `cls_loss`, `dfl_loss`, Precision, Recall, `mAP50`, and `mAP50-95`).
-   **Training Results (`schilder_v1`):** Trained on 803 images and validated on 201 images (~62,600 augmented views over 78 epochs in ~19 minutes before early stopping, with `best.pt` saved at epoch 58). Achieved **99.2% Recall**, **99.6% Precision**, **1.00 mAP50**, and **0.88 mAP50-95** (~2.6 ms GPU inference per image), scoring **20/20 (100%)** on a 20-image unseen test sample.
-   *Note:* `sign_keep_right` had 0 validation images in this training run and could not yet be evaluated (`sign_stop`, `sign_limit_ten`, `sign_limit_none`, `sign_no_entry`, and `sign_construction` all achieved `100.0%` recall and `1.00` mAP50; `sign_keep_left` reached `95.3%` recall, `100.0%` precision, and `0.999` mAP50).
