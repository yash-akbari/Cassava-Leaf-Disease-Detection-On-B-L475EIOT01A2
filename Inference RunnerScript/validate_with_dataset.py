#!/usr/bin/env python
"""
Validate model with 50 labeled test images
Compares predictions against ground truth labels
"""

import sys
import csv
import numpy as np
from pathlib import Path

try:
    from stm_ai_runner import AiRunner
except ImportError:
    print("Error: Failed to import AiRunner. Check PYTHONPATH setup.")
    sys.exit(1)


def load_images_csv(csv_path, normalize=True):
    """Load images from CSV (float values, one per row)"""
    images = []
    with open(csv_path, 'r') as f:
        reader = csv.reader(f)
        for row in reader:
            if row:
                img = np.array([float(x) for x in row], dtype=np.float32)
                images.append(img)
    return np.array(images)


def load_labels_csv(csv_path):
    """Load one-hot encoded labels from CSV"""
    labels = []
    with open(csv_path, 'r') as f:
        reader = csv.reader(f)
        for row in reader:
            if row:
                label = np.array([float(x) for x in row], dtype=np.float32)
                labels.append(label)
    return np.array(labels)


def quantize_to_int8(data, scale=0.003921569, zero_point=-128):
    """Quantize float data to int8"""
    quantized = np.round(data / scale + zero_point).astype(np.int8)
    return quantized


def main():
    data_dir = Path("custom_cnn48x48/result")
    images_csv = data_dir / "validation_50images.csv"
    labels_csv = data_dir / "validation_50labels.csv"

    if not images_csv.exists() or not labels_csv.exists():
        print(f"Error: Could not find validation files in {data_dir}")
        sys.exit(1)

    print("Loading validation data...")
    images = load_images_csv(images_csv)
    labels = load_labels_csv(labels_csv)

    print(f"  Loaded {len(images)} images: shape={images.shape}")
    print(f"  Loaded {len(labels)} labels: shape={labels.shape}")

    # Reshape images to 48x48x3
    images_reshaped = images.reshape(-1, 48, 48, 3)
    print(f"  Reshaped to: {images_reshaped.shape}")

    # Quantize to int8
    images_int8 = quantize_to_int8(images_reshaped)
    print(f"  Quantized to int8: min={images_int8.min()}, max={images_int8.max()}")

    # Connect to board
    print("\nConnecting to board...")
    runner = AiRunner()
    runner.connect('serial')

    if not runner.is_connected:
        print(f"Error: Connection failed - {runner.get_error()}")
        sys.exit(1)

    print("[OK] Connected")
    runner.summary()

    # Run inference on all samples
    print(f"\nRunning inference on {len(images_int8)} samples...")
    correct = 0
    predictions = []

    for i, img in enumerate(images_int8):
        # Run inference
        outputs, _ = runner.invoke(img[np.newaxis, ...], mode=AiRunner.Mode.IO_ONLY)

        # Dequantize output
        pred_quantized = outputs[0][0]
        pred_float = pred_quantized.astype(np.float32) * 0.003906250 - 128 * 0.003906250

        # Get predicted class
        pred_class = np.argmax(pred_float)
        true_class = np.argmax(labels[i])

        predictions.append(pred_class)
        if pred_class == true_class:
            correct += 1

        if (i + 1) % 10 == 0:
            print(f"  [{i+1}/{len(images_int8)}] Accuracy: {100*correct/(i+1):.1f}%")

    # Final results
    accuracy = 100 * correct / len(images_int8)
    print(f"\nFinal Results:")
    print(f"  Correct: {correct}/{len(images_int8)}")
    print(f"  Accuracy: {accuracy:.1f}%")

    # Per-class accuracy
    print(f"\nPer-Class Accuracy:")
    for class_id in range(5):
        class_mask = np.argmax(labels, axis=1) == class_id
        class_correct = sum((np.array(predictions)[class_mask] == class_id))
        class_total = class_mask.sum()
        if class_total > 0:
            class_acc = 100 * class_correct / class_total
            print(f"  Class {class_id}: {class_correct}/{class_total} ({class_acc:.1f}%)")

    runner.disconnect()
    print("\n[OK] Disconnected")


if __name__ == '__main__':
    main()
