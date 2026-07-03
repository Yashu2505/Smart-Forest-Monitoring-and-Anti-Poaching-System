# Dataset Information

This project does not use a custom dataset for training.

The object detection model is based on the pre-trained **SSD MobileNet V2** model trained on the **COCO (Common Objects in Context)** dataset.

## Dataset Used
- COCO (Common Objects in Context)

## Objects Used in This Project
- Person
- Bicycle
- Car
- Motorcycle
- Bus
- Truck

## Notes
- No additional training or fine-tuning was performed.
- The pre-trained model is used directly for real-time inference on the Raspberry Pi.
- Only the required object classes are considered for forest monitoring and anti-poaching detection.