import os
import json
import numpy as np
import pandas as pd
from PIL import Image
from sklearn.model_selection import train_test_split

# ── Config ────────────────────────────────────────────────────────────────────
IMG_SIZE  = 48
DATA_DIR  = 'train_images'                   # folder with .jpg images
CSV_PATH  = 'train.csv'                      # columns: image_id, label
JSON_PATH = 'label_num_to_disease_map.json'  # label index -> disease name

OUTPUT_DIR        = 'custom_cnn48x48/result/'
OUTPUT_LABELS_DIR = OUTPUT_DIR + 'labels/'

OUTPUT_IMAGES_CSV = OUTPUT_DIR + 'validation_images.csv'   # pixels only
OUTPUT_LABELS_CSV = OUTPUT_DIR + 'validation_labels.csv'   # one-hot labels
OUTPUT_LABELS_TXT = OUTPUT_LABELS_DIR + 'cassava_labels.txt'

NUM_CLASSES = 5
# ─────────────────────────────────────────────────────────────────────────────

os.makedirs(OUTPUT_DIR, exist_ok=True)
os.makedirs(OUTPUT_LABELS_DIR, exist_ok=True)

# Load CSV and label map
df          = pd.read_csv(CSV_PATH)
label_map   = json.load(open(JSON_PATH))
class_names = [label_map[str(i)] for i in range(NUM_CLASSES)]

# Same split as training notebook — random_state=42 gives identical test set
df['filepath'] = df['image_id'].apply(lambda x: os.path.join(DATA_DIR, x))
_, test_df = train_test_split(df, test_size=0.15, stratify=df['label'], random_state=42)
test_df = test_df.reset_index(drop=True)

print(f'Total test images : {len(test_df)}')
print(f'Image size        : {IMG_SIZE}x{IMG_SIZE}x3 = {IMG_SIZE*IMG_SIZE*3} pixels per row')
print()

# Remove old files
for f in [OUTPUT_IMAGES_CSV, OUTPUT_LABELS_CSV]:
    if os.path.exists(f):
        os.remove(f)

# ── Create both CSVs ──────────────────────────────────────────────────────────
for i, (_, row) in enumerate(test_df.iterrows()):

    # Pixel values — rescaled to [0, 1]
    img  = Image.open(row['filepath']).convert('RGB').resize((IMG_SIZE, IMG_SIZE))
    arr  = np.array(img, dtype=np.float32) / 255.0
    pixels = arr.flatten().reshape(1, -1)
    with open(OUTPUT_IMAGES_CSV, 'ab') as f:
        np.savetxt(f, pixels, delimiter=',')

    # One-hot label
    one_hot = [0.0] * NUM_CLASSES
    one_hot[int(row['label'])] = 1.0
    with open(OUTPUT_LABELS_CSV, 'a') as f:
        f.write(','.join([f'{v:.6f}' for v in one_hot]) + '\n')

    if (i + 1) % 100 == 0:
        print(f'  Processed {i+1}/{len(test_df)} images...')

# ── Stats ─────────────────────────────────────────────────────────────────────
img_kb   = os.path.getsize(OUTPUT_IMAGES_CSV) / 1024
label_kb = os.path.getsize(OUTPUT_LABELS_CSV) / 1024

print()
print('Pixel CSV :', OUTPUT_IMAGES_CSV)
print('Size      :', round(img_kb, 1), 'KB')
print(f'Shape     : ({len(test_df)}, {IMG_SIZE*IMG_SIZE*3})  <- pixels only')
print()
print('Label CSV :', OUTPUT_LABELS_CSV)
print('Size      :', round(label_kb, 1), 'KB')
print(f'Shape     : ({len(test_df)}, {NUM_CLASSES})  <- one-hot class index')
print()

# Verify shapes
images = np.loadtxt(OUTPUT_IMAGES_CSV, delimiter=',')
labels = np.loadtxt(OUTPUT_LABELS_CSV, delimiter=',')
print('Verified image shape :', images.shape)
print('Verified label shape :', labels.shape)
print('Example label row    :', labels[0])
print()
print('In STM32CubeIDE X-CUBE-AI Validation:')
print('  Input  -> validation_images.csv')
print('  Output -> validation_labels.csv')

# ── cassava_labels.txt ────────────────────────────────────────────────────────
if os.path.exists(OUTPUT_LABELS_TXT):
    os.remove(OUTPUT_LABELS_TXT)

with open(OUTPUT_LABELS_TXT, 'w') as f:
    for i, name in enumerate(class_names):
        f.write(f'{i},{name}\n')

print()
print('Labels txt:', OUTPUT_LABELS_TXT)
with open(OUTPUT_LABELS_TXT) as f:
    print(f.read())