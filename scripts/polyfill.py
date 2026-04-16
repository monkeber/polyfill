# This script is just for prototyping in Python to understand the process.

import cv2
import matplotlib.pyplot as plt
import numpy as np


def read_image(filepath: str, flags: int):
    im = cv2.imread(filepath, flags)
    if im is None:
        raise FileNotFoundError("Could not load image")

    return im


def show_image(mat, title):
    plt.figure()
    plt.imshow(mat, cmap="gray")
    plt.title(title)
    plt.axis("off")


def algo_straightforward(image, mask):
    """
    Find the labels in the mask, for each label extract the pixels from the image,
    find the unique colors and their counts, override all the pixels in the image
    corresponding to the current label.
    """
    labels_num, labels = cv2.connectedComponents(mask, None)
    for label in range(0, labels_num):
        label_mask = labels == label
        pixels = image[label_mask]
        pixels_packed = (
            pixels[:, 0].astype(np.uint32) << 16
            | pixels[:, 1].astype(np.uint32) << 8
            | pixels[:, 2].astype(np.uint32)
        )

        unique_color, counts = np.unique(pixels_packed, return_counts=True)

        color = unique_color[counts.argmax()]

        image[label_mask] = [color >> 16 & 0xFF, color >> 8 & 0xFF, color & 0xFF]

    return image


def algo_index_manipulation(image, mask):
    """
    Find the labels in the mask, reshape labels and the image in the flat arrays,
    sort the labels array and extract original indexes of the sorted labels, extact pixels and labels from flat arrays
    so that pixels/labels from one segment will be placed continuosly. Find split points where the label values change,
    split pixels into groups and find unique label ids in the array.

    Create a lookup table where we will store color for each index, after computing the color for each group we just
    create a new image from the lookup table.
    """
    labels_num, labels = cv2.connectedComponents(mask, None)

    labels_flat = labels.ravel()
    image_flat = image.reshape(-1, 3)

    sorted_indexes = np.argsort(labels_flat)

    labels_sorted = labels_flat[sorted_indexes]
    pixels_sorted = image_flat[sorted_indexes]

    # Move the points 1 to the right, since this is actually where the labels start. I got artifats without the move.
    split_points = np.asarray(np.diff(labels_sorted)).nonzero()[0] + 1
    pixel_groups = np.split(pixels_sorted, split_points)
    label_ids = labels_sorted[np.concatenate([[0], split_points])]

    lookup = np.zeros((labels_num, 3), dtype=np.uint8)

    for _, (lid, group) in enumerate(zip(label_ids, pixel_groups)):
        pixels_packed = (
            group[:, 0].astype(np.uint32) << 16
            | group[:, 1].astype(np.uint32) << 8
            | group[:, 2].astype(np.uint32)
        )
        unique_color, counts = np.unique(pixels_packed, return_counts=True)
        color = unique_color[counts.argmax()]
        lookup[lid] = [color >> 16 & 0xFF, color >> 8 & 0xFF, color & 0xFF]

    return lookup[labels]


def main():
    mask = read_image("../images/mask.png", cv2.IMREAD_GRAYSCALE)

    _, mask = cv2.threshold(mask, 127.0, 255, cv2.THRESH_BINARY)
    image = read_image("../images/color_mask.png", cv2.IMREAD_COLOR_RGB)

    processed_image = algo_straightforward(image.copy(), mask)
    processed_image_v2 = algo_index_manipulation(image.copy(), mask)

    # show_image(processed_image, "Straightforward method")
    # show_image(processed_image_v2, "Index method")
    # plt.show()


if __name__ == "__main__":
    main()
