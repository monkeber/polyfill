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


def main():
    mask = read_image("../images/mask.png", cv2.IMREAD_GRAYSCALE)

    _, mask = cv2.threshold(mask, 127.0, 255, cv2.THRESH_BINARY)
    image = read_image("../images/boat.jpg", cv2.IMREAD_COLOR_RGB)

    # show_image(image, "Original Image")

    labels_num, labels = cv2.connectedComponents(mask, None)

    for label in range(0, labels_num):
        label_mask = labels == label
        pixels = image[label_mask]
        pixels_packed = (
            pixels[:, 0].astype(np.uint32) << 16
            | pixels[:, 1].astype(np.uint32) << 8
            | pixels[:, 2].astype(np.uint32)
        )

        color = np.bincount(pixels_packed).argmax()
        r = color >> 16 & 0xFF
        g = color >> 8 & 0xFF
        b = color & 0xFF

        image[label_mask] = [r, g, b]

    # show_image(mask, "Mask")
    # show_image(labels, "Labels")
    # show_image(image, "Masked Image")
    # plt.show()


if __name__ == "__main__":
    main()
