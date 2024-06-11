import cv2
import imutils
import numpy as np

# Function to detect ball in a frame
def detect_ball(frame, lower_color, upper_color):
    # Convert the frame to HSV color space
    blurred = cv2.medianBlur(frame, 9)
    hsv_frame = cv2.cvtColor(blurred, cv2.COLOR_BGR2HSV)
    
    # Create a binary mask for the color of the ball
    mask = cv2.inRange(hsv_frame, lower_color, upper_color)
    
    # Apply morphological operations to remove noise
    mask = cv2.erode(mask, None, iterations=2)
    mask = cv2.dilate(mask, None, iterations=2)
    
    # Find contours in the mask
    cnts = cv2.findContours(mask.copy(), cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    cnts = imutils.grab_contours(cnts)

    
    if len(cnts) > 0:
        c = max(cnts, key=cv2.contourArea)
        ((x, y), radius) = cv2.minEnclosingCircle(c)
        
        # Check if the detected circle meets a minimum size requirement
        if radius > 10:
            return (int(x), int(y), int(radius))
    
    return None

# Example usage
cap = cv2.VideoCapture(0)  # Capture video from the first camera

# Define the HSV color range for the ball (example for a red ball)
lower_red = np.array([130, 116, 130])
upper_red = np.array([255, 255, 255])

while True:
    ret, frame = cap.read()
    if not ret:
        break
    
    # Detect the ball in the frame
    ball_position = detect_ball(frame, lower_red, upper_red)
    
    if ball_position:
        x, y, radius = ball_position
        # Draw the circle on the frame
        cv2.circle(frame, (x, y), radius, (0, 255, 0), 2)
    
    # Display the frame
    cv2.imshow('Ball Detection', frame)
    
    # Break the loop on 'q' key press
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()
