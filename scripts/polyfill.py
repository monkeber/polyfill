# This is just a prototyping in Python to understand the process.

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
    mask = read_image("../images/mask.png", cv2.IMREAD_GRAYSCALE)[0:100, 0:100]
    image = read_image("../images/color_mask.png", cv2.IMREAD_COLOR_RGB)[
        0:100, 0:100, :
    ]

    show_image(image, "Image1")

    labels_num, labels, stats, centroids = cv2.connectedComponentsWithStats(mask, None)

    for label in range(0, labels_num):
        pixels = image[labels == label]
        pixels_packed = (
            pixels[:, 0].astype(np.uint32) << 16
            | pixels[:, 1].astype(np.uint32) << 8
            | pixels[:, 2].astype(np.uint32)
        )

        color = np.bincount(pixels_packed).argmax()
        b = color >> 16 | 0xFF
        g = color >> 8 | 0xFF
        r = color | 0xFF

        print(b, g, r)
        print(color)

        image[labels == label, 0] = b
        image[labels == label, 1] = g
        image[labels == label, 2] = r

    show_image(mask, "Mask")
    show_image(labels, "Labels")
    show_image(image, "Image2")
    plt.show()


if __name__ == "__main__":
    main()
