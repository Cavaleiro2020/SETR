import cv2
import numpy as np

def find_first_circle(image, min_radius=20, max_radius=35, param1=50, param2=30):
  # Convert to grayscale
  gray = cv2.cvtColor(image, cv2.COLOR_BGR2GRAY)

  # Apply blur with a 3x3 kernel
  gray_blurred = cv2.blur(gray, (3, 3))

  # Detect circles using Hough Transform
  circles = cv2.HoughCircles(gray_blurred, cv2.HOUGH_GRADIENT, 1, 20,
                             param1=param1, param2=param2, minRadius=min_radius, maxRadius=max_radius)

  # Draw the first circle if found
  if circles is not None:
    circles = np.uint16(np.around(circles))  # Convert circle parameters to integers
    # Access the first circle in the first array element (circles[0][0])
    a, b, r = circles[0][0]
    cv2.circle(image, (a, b), r, (0, 255, 0), 2)  # Draw green circle outline
    cv2.circle(image, (a, b), 1, (0, 0, 255), 3)  # Draw small red circle at center
  else:
    print("No circle detected")

  return image

# Access camera and process frames
cap = cv2.VideoCapture(0)

if not cap.isOpened():
  print("Error: Cannot open camera")
  exit()

while True:
  ret, frame = cap.read()

  if ret:
    frame = find_first_circle(frame.copy())  # Operate on a copy to avoid modifying original frame
    cv2.imshow('Frame', frame)

    if cv2.waitKey(1) & 0xFF == ord('q'):
      break

  else:
    print("Error: Failed to capture frame")
    break

# Release resources
cap.release()
cv2.destroyAllWindows()
