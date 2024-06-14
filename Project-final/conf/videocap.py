import cv2
import numpy as np
from time import sleep
from picamera2 import Picamera2

# Function to detect ball in a frame
def detect_ball(frame, lower_color, upper_color):
	# Convert the frame to HSV color space
    # blurred = cv2.medianBlur(frame, 9)
    blurred = cv2.GaussianBlur(frame, (11, 11), 0)
    hsv_frame = cv2.cvtColor(blurred, cv2.COLOR_BGR2HSV)
    
    # Create a binary mask for the color of the ball
    mask = cv2.inRange(hsv_frame, lower_color, upper_color)
    
    # Apply morphological operations to remove noise
    mask = cv2.erode(mask, None, iterations=1)
    mask = cv2.dilate(mask, None, iterations=1)
    
    # Find contours in the mask
    cnts, _ = cv2.findContours(mask.copy(), cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    
    if len(cnts) > 0:
        c = max(cnts, key=cv2.contourArea)
        ((x, y), radius) = cv2.minEnclosingCircle(c)
        
        # Check if the detected circle meets a minimum size requirement
        if radius > 10:
            return (int(x), int(y), int(radius))
    
    return None

picam2 = Picamera2()
config = picam2.create_still_configuration(main={"size": (600, 600)})
config['controls']['FrameRate'] = 60
picam2.configure(config)
picam2.start()
sleep(5)

# Define the HSV color range for the ball (example for a red ball)
#lower_red = np.array([0, 114, 188])
#upper_red = np.array([255, 255, 255])
#lower_red = np.array([0, 0, 192])
#upper_red = np.array([105, 33, 255])

lower_red = np.array([0, 0, 58])
upper_red = np.array([255, 255, 255])

while True:
	frame = picam2.capture_array()
    # Detect the ball in the frame
	ball_position = detect_ball(frame, lower_red, upper_red)
    
	if ball_position:
		x, y, radius = ball_position
		# Draw the circle on the frame
		cv2.circle(frame, (x, y), radius, (0, 255, 0), 2)
        
	cv2.imshow('Frame', frame)

	if cv2.waitKey(1) & 0xFF == ord('q'):
		break

cap.release()
cv2.destroyAllWindows()
