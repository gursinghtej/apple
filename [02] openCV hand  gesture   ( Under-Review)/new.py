import cv2
import controller as cnt
from cvzone.HandTrackingModule import HandDetector

# Initialize hand detector
detector = HandDetector(detectionCon=0.8, maxHands=1)

# Start video capture
video = cv2.VideoCapture(0)

while True:
    ret, frame = video.read()
    if not ret:
        print("Failed to grab frame.")
        break

    frame = cv2.flip(frame, 1)  # Mirror the image
    hands, img = detector.findHands(frame)

    if hands:
        lmList = hands[0]['lmList']  # Get landmark list
        fingerUp = detector.fingersUp(hands[0])

        print(fingerUp)
        cnt.led(fingerUp)

        # Display finger count based on detection
        finger_count = fingerUp.count(1)
        cv2.putText(frame, f'Finger count: {finger_count}', (20, 460),
                    cv2.FONT_HERSHEY_COMPLEX, 1, (255, 255, 255), 1, cv2.LINE_AA)

    # Show the frame
    cv2.imshow("frame", frame)

    # Break on 'k' key
    if cv2.waitKey(1) & 0xFF == ord('k'):
        break

# Cleanup
video.release()
cv2.destroyAllWindows()
