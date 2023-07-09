import cv2
from cv2 import imread, cvtColor, COLOR_BGR2GRAY
from skimage.metrics import structural_similarity


def get_size(im):
    w, h, d = im.shape
    return (w, h)

def main(first, second):
    first_im = cv2.imread(first)
    first_sz = get_size(first_im)
    second_im = imread(second)
    second_sz = get_size(second_im)

    if first_sz != second_sz:
        print(f'Image sizes differ {first_sz} != {second_sz}')
        return False

    first_gs = cvtColor(first_im, COLOR_BGR2GRAY)
    second_gs = cvtColor(second_im, COLOR_BGR2GRAY)

    ssim = structural_similarity(first_gs, second_gs)
    print(f'SSIM Score is {ssim}')
    return True


if __name__ == '__main__':
    import sys
    import argparse

    parser = argparse.ArgumentParser(description='Compare two images')
    parser.add_argument('first', type=str,
                        help='First image path for comparison')
    parser.add_argument('second', type=str,
                        help='Second image path for comparison')
    args = parser.parse_args()
    same = main(args.first, args.second)
    sys.exit(0 if same else 1)
