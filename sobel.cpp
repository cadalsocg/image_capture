#include <iostream>
#include <vector>
#include <string>
#include <cmath> // sqrt() function
#include <opencv2/opencv.hpp>
#include </usr/include/opencv4/opencv2/opencv.hpp>
#include </usr/include/opencv4/opencv2/highgui.hpp>
#include </usr/include/opencv4/opencv2/imgproc/imgproc.hpp>

#define STB_IMAGE_IMPLEMENTATION 
#include "stb_image.h"

using namespace std;
using namespace cv;

void capture_image();

class ImageProcessor {
private:
    int width, height, chan;
    vector<unsigned char> raw_my_image;
    vector<double> sobel_image;
    vector<vector<unsigned char>> new_image = vector<vector<unsigned char>>(48, vector<unsigned char>(48,0));

public:
    // Stores image into a 1D array with values from 0-255 and saves it to a new variable before freeing the storage
    bool loadImage(string filename) {
        unsigned char* my_image = stbi_load(filename.c_str(), &width, &height, &chan, 1);
        if (!my_image) {cout << "Error loading image...\n"; return false;}

        raw_my_image.assign(my_image, my_image + (width * height));  // using vector to store image data
        stbi_image_free(my_image);
        return true;
    }

    void applySobel() {

        sobel_image.assign(width * height, 0); // initializes vector with zeros

        // using arrays for the masks since its value and size won't change 
        int Gx[3][3] = {
            {-1, 0, 1},
            {-2, 0, 2},
            {-1, 0, 1}
        };

        int Gy[3][3] = {
            {-1, -2, -1},
            { 0,  0,  0},
            { 1,  2,  1}
        };

        // applying the masks
        for (int i = 1; i < height - 1; i++) { // i=1:n-2
            for (int j = 1; j < width - 1; j++) { // j=1:m-2

                double sumX = 0;
                double sumY = 0;

                // Look at the 3x3 area around the pixel (i,j)
                for (int m = -1; m <= 1; m++) {
                    for (int n = -1; n <= 1; n++) {
                        int pixel = raw_my_image[(i + m) * width + (j + n)];
                        sumX += pixel * Gx[m + 1][n + 1]; // multiply pixel by the matching Gx element
                        sumY += pixel * Gy[m + 1][n + 1];
                    }
                }

                double magnitude = sqrt(sumX * sumX + sumY * sumY);
                sobel_image[(i * width) + j] = magnitude;
            }
        }

        // Normalize to 0–255
        double maxVal = 0;
        for (double v : sobel_image)
            if (v > maxVal) maxVal = v; // find the greatest

        if (maxVal > 0) {
            for (double &v : sobel_image) // &v modifies the original vector
                v = (v / maxVal) * 255.0; // scale to 255
        }
    }

    // Resolution reduction using Adjacent-Averaging
    void downsample() {
        // Block of pixels to average
        double yScale = (double)height / 48; // rows
        double xScale = (double)width / 48; // columns

        for (int h = 0; h < 48; h++) {
            for (int w = 0; w < 48; w++) {

                double sum = 0.0;
                int count = 0;

                // Map the old block of pixels to the new pixel
                int y_start = h * yScale;
                int y_end   = (h + 1) * yScale;
                int x_start = w * xScale;
                int x_end   = (w + 1) * xScale;
                
                // Loop through original image 
                for (int y = y_start; y < y_end; y++) {
                    for (int x = x_start; x < x_end; x++) {
                        sum += sobel_image[(y * width) + x]; // 1D array indexing
                        count++;
                    }
                }
                
                // create the 48 * 48 image using the average
                new_image[h][w] = (count > 0) ? (sum / count) : 0; // count > 0 is a safeguard for dividing by zero
            }
        }
    }

    void display() {
        const char* PIXEL = u8"\u2588";  // Solid block

        for (int i = 0; i < 48; i++) {
            for (int j = 0; j < 48; j++) {
                if (new_image[i][j] > 10)  // Threshold, may need to change
                    cout << PIXEL;
                else
                    cout << " ";
            }
            cout << endl;
        }
    }
};


int main() {
    capture_image();

    ImageProcessor processor;

    if (processor.loadImage("gray.jpg")) {
        processor.applySobel();
        processor.downsample();
        processor.display();
    } else {
        cout << "Failed to process image file." << endl;
    }

    return 0;
}

// Capture image using OpenCV
void capture_image() {
    VideoCapture camera(0); // open camera instance
    if (!camera.isOpened())
    {
    cout << "Unable to open camera!" << endl;
    }
    // create window to display images
    namedWindow("RADXA_Camera", WINDOW_NORMAL);
    // variables to capture and resize image
    Mat frame;
    Mat resized_frame;
    // variable to convert to grayscale
    Mat grayMat;
    // capture and resize frame
    camera >> frame;
    resize(frame, resized_frame, Size(672,480));
    // convert to grayscale
    cvtColor(resized_frame, grayMat, COLOR_BGR2GRAY);
    // display frame until user presses a key
    /*while (1)
    {
    imshow("RADXA_Camera", grayMat); // show image
    if (waitKey(10) >= 0) break; // wait 10ms for keypress
    }*/
    // writing the image to the directory as JPEG
    bool check = imwrite("gray.jpg", grayMat);
    if (!check) cout << "Image save failed!" << endl;
    else cout << "Successfully saved the image." << endl;
    cout << "Finished!" << endl;
}