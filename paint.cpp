// Roll number: 26XXXXX

#include <iostream>
#include <fstream>
#include "helper.h"
#include "picture.h"
using namespace std;

int absolute(int number)
{
    if (number < 0)
        return -number;
    return number;
}

int limit(int value, int low, int high)
{
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

int round_number(double value)
{
    if (value >= 0)
        return (int)(value + 0.5);
    return (int)(value - 0.5);
}

double my_sin(double degrees)
{
    while (degrees > 180)
        degrees = degrees - 360;
    while (degrees < -180)
        degrees = degrees + 360;
    if (degrees > 90)
        degrees = 180 - degrees;
    if (degrees < -90)
        degrees = -180 - degrees;

    double x = degrees * 3.14159265 / 180;
    double x2 = x * x;
    double term = x;
    double result = x;
    term = term * x2 / (2 * 3);
    result = result - term;
    term = term * x2 / (4 * 5);
    result = result + term;
    term = term * x2 / (6 * 7);
    result = result - term;
    term = term * x2 / (8 * 9);
    result = result + term;
    return result;
}

double my_cos(double degrees)
{
    return my_sin(degrees + 90);
}

Picture tempPicture;

void put_number(unsigned char header[], int at, int value)
{
    header[at] = value % 256;
    header[at + 1] = (value / 256) % 256;
    header[at + 2] = (value / 65536) % 256;
    header[at + 3] = (value / 16777216) % 256;
}

unsigned int get_number(unsigned char header[], int at)
{
    unsigned int value = header[at];
    value = value + header[at + 1] * 256;
    value = value + header[at + 2] * 65536;
    value = value + header[at + 3] * 16777216;
    return value;
}

bool load_bmp(Picture& img, const char* filename)
{
    ifstream file(filename, ios::binary);
    if (!file) {
        cout << filename << " could not be opened." << endl;
        return false;
    }

    unsigned char header[54];
    file.read((char*)header, 54);
    if (file.gcount() < 54 || header[0] != 'B' || header[1] != 'M') {
        cout << filename << " is not a BMP file." << endl;
        return false;
    }

    unsigned int offset = get_number(header, 10);
    unsigned int width = get_number(header, 18);
    unsigned int height = get_number(header, 22);
    int bits = header[28];
    unsigned int compression = get_number(header, 30);

    if (bits != 24 || compression != 0) {
        cout << filename << " must be an uncompressed 24-bit BMP." << endl;
        return false;
    }
    if (width < 1 || height < 1 || width > 1000 || height > 1000) {
        cout << filename << " must be between 1 x 1 and 1000 x 1000." << endl;
        return false;
    }

    int rowBytes = ((width * 3 + 3) / 4) * 4;
    unsigned char row[3004];
    file.seekg(offset, ios::beg);

    for (int y = height - 1; y >= 0; y--) {
        file.read((char*)row, rowBytes);
        if (file.gcount() != rowBytes) {
            cout << "The pixels of " << filename << " are incomplete." << endl;
            return false;
        }
        for (int x = 0; x < (int)width; x++) {
            img.pic[y][x][0] = row[x * 3 + 2];
            img.pic[y][x][1] = row[x * 3 + 1];
            img.pic[y][x][2] = row[x * 3];
        }
    }
    img.W = width;
    img.H = height;
    return true;
}

bool save_bmp(Picture& img, const char* filename)
{
    int rowBytes = ((img.W * 3 + 3) / 4) * 4;
    int dataSize = rowBytes * img.H;

    unsigned char header[54];
    for (int i = 0; i < 54; i++)
        header[i] = 0;
    header[0] = 'B';
    header[1] = 'M';
    put_number(header, 2, 54 + dataSize);
    put_number(header, 10, 54);
    put_number(header, 14, 40);
    put_number(header, 18, img.W);
    put_number(header, 22, img.H);
    put_number(header, 26, 1);
    header[28] = 24;
    put_number(header, 34, dataSize);

    ofstream file(filename, ios::binary);
    if (!file) {
        cout << filename << " could not be created." << endl;
        return false;
    }
    file.write((char*)header, 54);

    unsigned char row[3004];
    for (int y = img.H - 1; y >= 0; y--) {
        for (int k = 0; k < rowBytes; k++)
            row[k] = 0;
        for (int x = 0; x < img.W; x++) {
            row[x * 3] = img.pic[y][x][2];
            row[x * 3 + 1] = img.pic[y][x][1];
            row[x * 3 + 2] = img.pic[y][x][0];
        }
        file.write((char*)row, rowBytes);
    }
    file.close();
    return true;
}

void blank_canvas(Picture& img, int width, int height, Colour colour)
{
    width = limit(width, 1, 1000);
    height = limit(height, 1, 1000);
    img.W = width;
    img.H = height;
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++)
            set_pixel(img, x, y, colour);
}

void set_pixel(Picture& img, int x, int y, Colour colour)
{
    if (x < 0 || x >= img.W || y < 0 || y >= img.H)
        return;
    img.pic[y][x][0] = colour.r;
    img.pic[y][x][1] = colour.g;
    img.pic[y][x][2] = colour.b;
}

void dot(Picture& img, int x, int y, Pen pen)
{
    int r = pen.size / 2;
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++)
            if (dx * dx + dy * dy <= r * r)
                set_pixel(img, x + dx, y + dy, pen.colour);
}

void line(Picture& img, int x1, int y1, int x2, int y2, Pen pen)
{
    int dx = absolute(x2 - x1);
    int dy = absolute(y2 - y1);
    int stepX = 1;
    if (x1 > x2)
        stepX = -1;
    int stepY = 1;
    if (y1 > y2)
        stepY = -1;
    int error = dx - dy;

    while (true) {
        dot(img, x1, y1, pen);
        if (x1 == x2 && y1 == y2)
            break;
        int twice = 2 * error;
        if (twice > -dy) {
            error = error - dy;
            x1 = x1 + stepX;
        }
        if (twice < dx) {
            error = error + dx;
            y1 = y1 + stepY;
        }
    }
}

void rectangle(Picture& img, int x1, int y1, int x2, int y2, Pen pen)
{
    if (x1 > x2) {
        int t = x1;
        x1 = x2;
        x2 = t;
    }
    if (y1 > y2) {
        int t = y1;
        y1 = y2;
        y2 = t;
    }

    if (pen.filled) {
        for (int y = y1; y <= y2; y++)
            for (int x = x1; x <= x2; x++)
                set_pixel(img, x, y, pen.colour);
        return;
    }

    for (int k = 0; k < pen.size; k++) {
        int left = x1 + k;
        int right = x2 - k;
        int top = y1 + k;
        int bottom = y2 - k;
        if (left > right || top > bottom)
            break;
        for (int x = left; x <= right; x++) {
            set_pixel(img, x, top, pen.colour);
            set_pixel(img, x, bottom, pen.colour);
        }
        for (int y = top; y <= bottom; y++) {
            set_pixel(img, left, y, pen.colour);
            set_pixel(img, right, y, pen.colour);
        }
    }
}

void circle(Picture& img, int cx, int cy, int radius, Pen pen)
{
    int inner = radius - pen.size;
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            int d = dx * dx + dy * dy;
            if (d > radius * radius)
                continue;
            if (!pen.filled && inner >= 0 && d <= inner * inner)
                continue;
            set_pixel(img, cx + dx, cy + dy, pen.colour);
        }
    }
}

int side(int ax, int ay, int bx, int by, int px, int py)
{
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

void triangle(Picture& img, int x1, int y1, int x2, int y2, int x3, int y3, Pen pen)
{
    if (!pen.filled) {
        line(img, x1, y1, x2, y2, pen);
        line(img, x2, y2, x3, y3, pen);
        line(img, x3, y3, x1, y1, pen);
        return;
    }

    int left = x1;
    if (x2 < left)
        left = x2;
    if (x3 < left)
        left = x3;
    int right = x1;
    if (x2 > right)
        right = x2;
    if (x3 > right)
        right = x3;
    int top = y1;
    if (y2 < top)
        top = y2;
    if (y3 < top)
        top = y3;
    int bottom = y1;
    if (y2 > bottom)
        bottom = y2;
    if (y3 > bottom)
        bottom = y3;

    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++) {
            int a = side(x1, y1, x2, y2, x, y);
            int b = side(x2, y2, x3, y3, x, y);
            int c = side(x3, y3, x1, y1, x, y);
            if (a >= 0 && b >= 0 && c >= 0)
                set_pixel(img, x, y, pen.colour);
            else if (a <= 0 && b <= 0 && c <= 0)
                set_pixel(img, x, y, pen.colour);
        }
    }
}

void arc(Picture& img, int cx, int cy, int radius, int startDegrees, int endDegrees, Pen pen)
{
    while (endDegrees < startDegrees)
        endDegrees = endDegrees + 360;

    for (double angle = startDegrees; angle <= endDegrees; angle = angle + 0.25) {
        int x = cx + round_number(radius * my_cos(angle));
        int y = cy - round_number(radius * my_sin(angle));
        dot(img, x, y, pen);
    }
}

void shape(Picture& img, ShapeType type, int x1, int y1, int x2, int y2, Pen pen, int arcStart, int arcEnd)
{
    int dx = x2 - x1;
    int dy = y2 - y1;
    int radius = 0;
    while ((radius + 1) * (radius + 1) <= dx * dx + dy * dy)
        radius++;

    if (type == SHAPE_LINE)
        line(img, x1, y1, x2, y2, pen);
    else if (type == SHAPE_RECTANGLE)
        rectangle(img, x1, y1, x2, y2, pen);
    else if (type == SHAPE_CIRCLE)
        circle(img, x1, y1, radius, pen);
    else if (type == SHAPE_TRIANGLE)
        triangle(img, (x1 + x2) / 2, y1, x1, y2, x2, y2, pen);
    else if (type == SHAPE_ARC)
        arc(img, x1, y1, radius, arcStart, arcEnd, pen);
}

void stretch(Picture& img, int newWidth, int newHeight)
{
    newWidth = limit(newWidth, 1, 1000);
    newHeight = limit(newHeight, 1, 1000);

    tempPicture = img;
    for (int y = 0; y < newHeight; y++) {
        int oldY = y * tempPicture.H / newHeight;
        for (int x = 0; x < newWidth; x++) {
            int oldX = x * tempPicture.W / newWidth;
            for (int c = 0; c < 3; c++)
                img.pic[y][x][c] = tempPicture.pic[oldY][oldX][c];
        }
    }
    img.W = newWidth;
    img.H = newHeight;
}

void scale(Picture& img, int percent)
{
    percent = limit(percent, 1, 1000);
    stretch(img, img.W * percent / 100, img.H * percent / 100);
}

bool crop(Picture& img, int x1, int y1, int x2, int y2)
{
    if (x1 > x2) {
        int t = x1;
        x1 = x2;
        x2 = t;
    }
    if (y1 > y2) {
        int t = y1;
        y1 = y2;
        y2 = t;
    }
    x1 = limit(x1, 0, img.W - 1);
    x2 = limit(x2, 0, img.W - 1);
    y1 = limit(y1, 0, img.H - 1);
    y2 = limit(y2, 0, img.H - 1);

    int newWidth = x2 - x1 + 1;
    int newHeight = y2 - y1 + 1;
    if (newWidth < 2 || newHeight < 2)
        return false;

    tempPicture = img;
    for (int y = 0; y < newHeight; y++)
        for (int x = 0; x < newWidth; x++)
            for (int c = 0; c < 3; c++)
                img.pic[y][x][c] = tempPicture.pic[y1 + y][x1 + x][c];
    img.W = newWidth;
    img.H = newHeight;
    return true;
}

void border(Picture& img, int thickness, Colour colour)
{
    while (thickness > 0 && (img.W + 2 * thickness > 1000 || img.H + 2 * thickness > 1000))
        thickness--;
    if (thickness < 1)
        return;

    tempPicture = img;
    img.W = tempPicture.W + 2 * thickness;
    img.H = tempPicture.H + 2 * thickness;
    for (int y = 0; y < img.H; y++)
        for (int x = 0; x < img.W; x++)
            set_pixel(img, x, y, colour);
    for (int y = 0; y < tempPicture.H; y++)
        for (int x = 0; x < tempPicture.W; x++)
            for (int c = 0; c < 3; c++)
                img.pic[y + thickness][x + thickness][c] = tempPicture.pic[y][x][c];
}

void frame(Picture& img, int thickness, Colour colour)
{
    int smaller = img.W;
    if (img.H < smaller)
        smaller = img.H;
    thickness = limit(thickness, 1, smaller / 4);

    Pen outer = { colour, thickness, false };
    rectangle(img, 0, 0, img.W - 1, img.H - 1, outer);

    int thin = thickness / 3;
    if (thin < 1)
        thin = 1;
    int inset = thickness * 2;
    if (2 * (inset + thin) < smaller) {
        Pen inner = { colour, thin, false };
        rectangle(img, inset, inset, img.W - 1 - inset, img.H - 1 - inset, inner);
    }
}

void mirror(Picture& img, bool leftRight)
{
    if (leftRight) {
        for (int y = 0; y < img.H; y++) {
            for (int x = 0; x < img.W / 2; x++) {
                int other = img.W - 1 - x;
                for (int c = 0; c < 3; c++) {
                    unsigned char t = img.pic[y][x][c];
                    img.pic[y][x][c] = img.pic[y][other][c];
                    img.pic[y][other][c] = t;
                }
            }
        }
    }
    else {
        for (int y = 0; y < img.H / 2; y++) {
            int other = img.H - 1 - y;
            for (int x = 0; x < img.W; x++) {
                for (int c = 0; c < 3; c++) {
                    unsigned char t = img.pic[y][x][c];
                    img.pic[y][x][c] = img.pic[other][x][c];
                    img.pic[other][x][c] = t;
                }
            }
        }
    }
}

void tint(Picture& img, Colour colour, int percent)
{
    percent = limit(percent, 0, 100);
    for (int y = 0; y < img.H; y++) {
        for (int x = 0; x < img.W; x++) {
            img.pic[y][x][0] = (img.pic[y][x][0] * (100 - percent) + colour.r * percent) / 100;
            img.pic[y][x][1] = (img.pic[y][x][1] * (100 - percent) + colour.g * percent) / 100;
            img.pic[y][x][2] = (img.pic[y][x][2] * (100 - percent) + colour.b * percent) / 100;
        }
    }
}

void grey(Picture& img)
{
    for (int y = 0; y < img.H; y++) {
        for (int x = 0; x < img.W; x++) {
            int g = (299 * img.pic[y][x][0] + 587 * img.pic[y][x][1] + 114 * img.pic[y][x][2]) / 1000;
            img.pic[y][x][0] = g;
            img.pic[y][x][1] = g;
            img.pic[y][x][2] = g;
        }
    }
}

void red(Picture& img)
{
    for (int y = 0; y < img.H; y++) {
        for (int x = 0; x < img.W; x++) {
            img.pic[y][x][1] = 0;
            img.pic[y][x][2] = 0;
        }
    }
}

char fontLetters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .:-!?";

char fontTable[42][7][6] = {
    { ".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#" },
    { "####.", "#...#", "#...#", "####.", "#...#", "#...#", "####." },
    { ".###.", "#...#", "#....", "#....", "#....", "#...#", ".###." },
    { "####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####." },
    { "#####", "#....", "#....", "####.", "#....", "#....", "#####" },
    { "#####", "#....", "#....", "####.", "#....", "#....", "#...." },
    { ".###.", "#...#", "#....", "#.###", "#...#", "#...#", ".###." },
    { "#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#" },
    { ".###.", "..#..", "..#..", "..#..", "..#..", "..#..", ".###." },
    { "..###", "...#.", "...#.", "...#.", "...#.", "#..#.", ".##.." },
    { "#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#" },
    { "#....", "#....", "#....", "#....", "#....", "#....", "#####" },
    { "#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#" },
    { "#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#" },
    { ".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###." },
    { "####.", "#...#", "#...#", "####.", "#....", "#....", "#...." },
    { ".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#" },
    { "####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#" },
    { ".####", "#....", "#....", ".###.", "....#", "....#", "####." },
    { "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.." },
    { "#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###." },
    { "#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.." },
    { "#...#", "#...#", "#...#", "#.#.#", "#.#.#", "##.##", "#...#" },
    { "#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#" },
    { "#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.." },
    { "#####", "....#", "...#.", "..#..", ".#...", "#....", "#####" },
    { ".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###." },
    { "..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###." },
    { ".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####" },
    { "#####", "...#.", "..#..", "...#.", "....#", "#...#", ".###." },
    { "...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#." },
    { "#####", "#....", "####.", "....#", "....#", "#...#", ".###." },
    { "..##.", ".#...", "#....", "####.", "#...#", "#...#", ".###." },
    { "#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..." },
    { ".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###." },
    { ".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.." },
    { ".....", ".....", ".....", ".....", ".....", ".....", "....." },
    { ".....", ".....", ".....", ".....", ".....", ".##..", ".##.." },
    { ".....", ".##..", ".##..", ".....", ".##..", ".##..", "....." },
    { ".....", ".....", ".....", "#####", ".....", ".....", "....." },
    { "..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#.." },
    { ".###.", "#...#", "....#", "...#.", "..#..", ".....", "..#.." }};

int find_character(char ch)
{
    if (ch >= 'a' && ch <= 'z')
        ch = ch - 'a' + 'A';
    for (int k = 0; k < 42; k++)
        if (fontLetters[k] == ch)
            return k;
    return -1;
}

void text(Picture& img, const char* words, int x, int y, int size, Colour colour)
{
    if (size < 1)
        size = 1;

    int penX = x;
    for (int i = 0; words[i] != '\0'; i++) {
        int k = find_character(words[i]);
        if (k == -1)
            k = find_character('?');

        for (int row = 0; row < 7; row++) {
            for (int col = 0; col < 5; col++) {
                if (fontTable[k][row][col] == '#') {
                    for (int dy = 0; dy < size; dy++)
                        for (int dx = 0; dx < size; dx++)
                            set_pixel(img, penX + col * size + dx, y + row * size + dy, colour);
                }
            }
        }
        penX = penX + 6 * size;
    }
}

bool is_ink(Picture& img, int x, int y, Colour background)
{
    if (x < 0 || x >= img.W || y < 0 || y >= img.H)
        return false;
    int difference = absolute(img.pic[y][x][0] - background.r)
                   + absolute(img.pic[y][x][1] - background.g)
                   + absolute(img.pic[y][x][2] - background.b);
    return difference > 150;
}

bool column_has_ink(Picture& img, int x, int top, int bottom, Colour background)
{
    for (int y = top; y <= bottom; y++)
        if (is_ink(img, x, y, background))
            return true;
    return false;
}

char find_digit(Picture& img, int left, int top, int size, Colour background)
{
    int bestDigit = 0;
    int bestWrong = 1000;

    for (int d = 0; d < 10; d++) {
        int k = 26 + d;

        int firstCol = -1;
        for (int col = 0; col < 5; col++)
            for (int row = 0; row < 7; row++)
                if (fontTable[k][row][col] == '#' && firstCol == -1)
                    firstCol = col;

        int startX = left - firstCol * size;
        int wrong = 0;
        for (int row = 0; row < 7; row++) {
            for (int col = 0; col < 5; col++) {
                int px = startX + col * size + size / 2;
                int py = top + row * size + size / 2;
                bool ink = is_ink(img, px, py, background);
                bool wanted = (fontTable[k][row][col] == '#');
                if (ink != wanted)
                    wrong++;
            }
        }
        if (wrong < bestWrong) {
            bestWrong = wrong;
            bestDigit = d;
        }
    }

    if (bestWrong > 6)
        return '?';
    return '0' + bestDigit;
}

int read_digits(Picture& img, int x1, int y1, int x2, int y2, char answer[], int maxLength)
{
    answer[0] = '\0';
    if (x1 > x2) {
        int t = x1;
        x1 = x2;
        x2 = t;
    }
    if (y1 > y2) {
        int t = y1;
        y1 = y2;
        y2 = t;
    }
    x1 = limit(x1, 0, img.W - 1);
    x2 = limit(x2, 0, img.W - 1);
    y1 = limit(y1, 0, img.H - 1);
    y2 = limit(y2, 0, img.H - 1);

    Colour background;
    background.r = img.pic[y1][x1][0];
    background.g = img.pic[y1][x1][1];
    background.b = img.pic[y1][x1][2];

    int top = -1;
    int bottom = -1;
    for (int y = y1; y <= y2; y++) {
        for (int x = x1; x <= x2; x++) {
            if (is_ink(img, x, y, background)) {
                if (top == -1)
                    top = y;
                bottom = y;
            }
        }
    }
    if (top == -1)
        return 0;

    int size = (bottom - top + 1) / 7;
    if (size < 1)
        return 0;

    int count = 0;
    int lastRight = -1;
    int x = x1;
    while (x <= x2 && count < maxLength - 2) {
        if (!column_has_ink(img, x, top, bottom, background)) {
            x++;
            continue;
        }

        int left = x;
        while (x <= x2 && column_has_ink(img, x, top, bottom, background))
            x++;
        int right = x - 1;

        if (lastRight != -1 && left - lastRight - 1 >= 5 * size) {
            answer[count] = ' ';
            count++;
        }
        lastRight = right;

        answer[count] = find_digit(img, left, top, size, background);
        count++;
    }
    answer[count] = '\0';
    return count;
}

bool read_number(int& number)
{
    bool changed = false;

    for (int digit = 0; digit <= 9; digit++) {
        if (is_key_pressed('0' + digit) || is_key_pressed(320 + digit)) {
            if (number < 10000)
                number = number * 10 + digit;
            changed = true;
        }
    }
    if (is_key_pressed(259)) {
        number = number / 10;
        changed = true;
    }
    if (changed)
        cout << "   number = " << number << endl;

    if (is_key_pressed(257) || is_key_pressed(335))
        return true;
    return false;
}

bool read_text(char buffer[], int maxLength)
{
    int length = 0;
    while (buffer[length] != '\0')
        length++;

    for (int key = 'A'; key <= 'Z'; key++)
        if (is_key_pressed(key) && length < maxLength - 1) {
            buffer[length] = key;
            length++;
        }
    for (int key = '0'; key <= '9'; key++)
        if (is_key_pressed(key) && length < maxLength - 1) {
            buffer[length] = key;
            length++;
        }
    if (is_key_pressed(32) && length < maxLength - 1) {
        buffer[length] = ' ';
        length++;
    }
    if (is_key_pressed(46) && length < maxLength - 1) {
        buffer[length] = '.';
        length++;
    }
    if (is_key_pressed(45) && length < maxLength - 1) {
        buffer[length] = '-';
        length++;
    }
    if (is_key_pressed(259) && length > 0)
        length--;

    buffer[length] = '\0';
    if (is_key_pressed(257))
        return true;
    return false;
}

Picture canvas;
Picture shown;
Picture backup;

enum Tool {
    TOOL_PENCIL, TOOL_LINE, TOOL_RECTANGLE, TOOL_CIRCLE, TOOL_TRIANGLE, TOOL_ARC,
    TOOL_CROP, TOOL_READ, TOOL_TEXT
};

enum Question {
    ASK_NOTHING, ASK_SCALE, ASK_WIDTH, ASK_HEIGHT, ASK_BORDER, ASK_FRAME, ASK_TINT, ASK_WORDS
};

Tool tool = TOOL_PENCIL;
Question asking = ASK_NOTHING;
Pen pen = { { 0, 0, 0 }, 3, false };
Colour palette[9] = {
    { 0, 0, 0 }, { 255, 255, 255 }, { 220, 0, 0 }, { 0, 160, 0 }, { 0, 0, 220 },
    { 255, 220, 0 }, { 255, 130, 0 }, { 150, 0, 200 }, { 255, 130, 180 }
};
int arcStart = 0;
int arcEnd = 180;

bool dragging = false;
int startX = 0;
int startY = 0;
int lastX = 0;
int lastY = 0;

int typedNumber = 0;
int newWidth = 0;
char typedWords[40] = "";
char message[80] = "";
double messageUntil = 0;

void show_message(const char* words)
{
    int i = 0;
    while (words[i] != '\0' && i < 79) {
        message[i] = words[i];
        i++;
    }
    message[i] = '\0';
    messageUntil = get_time() + 3.0;
    cout << words << endl;
}

void remember()
{
    backup = canvas;
}

void ask(Question what)
{
    asking = what;
    typedNumber = 0;
    typedWords[0] = '\0';
    if (what == ASK_SCALE)
        cout << "Type the scale in percent (100 = same size) and press Enter." << endl;
    else if (what == ASK_WIDTH)
        cout << "Type the new WIDTH and press Enter." << endl;
    else if (what == ASK_HEIGHT)
        cout << "Type the new HEIGHT and press Enter." << endl;
    else if (what == ASK_BORDER)
        cout << "Type the border thickness and press Enter." << endl;
    else if (what == ASK_FRAME)
        cout << "Type the frame thickness and press Enter." << endl;
    else if (what == ASK_TINT)
        cout << "Type the tint strength 0-100 and press Enter." << endl;
    else if (what == ASK_WORDS)
        cout << "Type your text and press Enter, then click on the picture." << endl;
}

void number_to_text(int number, char out[])
{
    char reversed[12];
    int n = 0;
    if (number == 0) {
        reversed[n] = '0';
        n++;
    }
    while (number > 0) {
        reversed[n] = '0' + number % 10;
        n++;
        number = number / 10;
    }
    for (int i = 0; i < n; i++)
        out[i] = reversed[n - 1 - i];
    out[n] = '\0';
}

void draw_prompt(Picture& img)
{
    char line[80] = "";
    const char* question = "";
    if (asking == ASK_SCALE)
        question = "SCALE %: ";
    else if (asking == ASK_WIDTH)
        question = "NEW WIDTH: ";
    else if (asking == ASK_HEIGHT)
        question = "NEW HEIGHT: ";
    else if (asking == ASK_BORDER)
        question = "BORDER SIZE: ";
    else if (asking == ASK_FRAME)
        question = "FRAME SIZE: ";
    else if (asking == ASK_TINT)
        question = "TINT 0-100: ";
    else if (asking == ASK_WORDS)
        question = "TEXT: ";

    int length = 0;
    for (int i = 0; question[i] != '\0'; i++) {
        line[length] = question[i];
        length++;
    }
    if (asking == ASK_WORDS) {
        for (int i = 0; typedWords[i] != '\0'; i++) {
            line[length] = typedWords[i];
            length++;
        }
    }
    else {
        char digits[12];
        number_to_text(typedNumber, digits);
        for (int i = 0; digits[i] != '\0'; i++) {
            line[length] = digits[i];
            length++;
        }
    }
    line[length] = '_';
    line[length + 1] = '\0';

    Colour black = { 0, 0, 0 };
    Colour white = { 255, 255, 255 };
    Pen fill = { black, 1, true };
    rectangle(img, 0, 0, img.W - 1, 22, fill);
    text(img, line, 4, 4, 2, white);
}

void finish_question()
{
    if (asking == ASK_WORDS) {
        asking = ASK_NOTHING;
        if (typedWords[0] != '\0') {
            tool = TOOL_TEXT;
            show_message("Click where the text should go.");
        }
        return;
    }

    if (asking == ASK_WIDTH) {
        newWidth = typedNumber;
        ask(ASK_HEIGHT);
        return;
    }

    remember();
    if (asking == ASK_HEIGHT)
        stretch(canvas, newWidth, typedNumber);
    else if (asking == ASK_SCALE)
        scale(canvas, typedNumber);
    else if (asking == ASK_BORDER)
        border(canvas, typedNumber, pen.colour);
    else if (asking == ASK_FRAME)
        frame(canvas, typedNumber, pen.colour);
    else if (asking == ASK_TINT)
        tint(canvas, pen.colour, typedNumber);
    asking = ASK_NOTHING;
    show_message("Done.");
}

void handle_keys()
{
    for (int i = 0; i < 9; i++)
        if (is_key_pressed('1' + i))
            pen.colour = palette[i];

    if (is_key_pressed('P'))
        tool = TOOL_PENCIL;
    if (is_key_pressed('L'))
        tool = TOOL_LINE;
    if (is_key_pressed('R'))
        tool = TOOL_RECTANGLE;
    if (is_key_pressed('O'))
        tool = TOOL_CIRCLE;
    if (is_key_pressed('T'))
        tool = TOOL_TRIANGLE;
    if (is_key_pressed('A'))
        tool = TOOL_ARC;
    if (is_key_pressed('K'))
        tool = TOOL_CROP;
    if (is_key_pressed('V'))
        tool = TOOL_READ;

    if (is_key_pressed(265) && pen.size < 50) {
        pen.size++;
        cout << "Pen size: " << pen.size << endl;
    }
    if (is_key_pressed(264) && pen.size > 1) {
        pen.size--;
        cout << "Pen size: " << pen.size << endl;
    }
    if (is_key_pressed(32)) {
        pen.filled = !pen.filled;
        if (pen.filled)
            show_message("Shapes are FILLED.");
        else
            show_message("Shapes are OUTLINES.");
    }
    if (is_key_pressed(262)) {
        arcEnd = (arcEnd + 15) % 360;
        cout << "Arc goes from " << arcStart << " to " << arcEnd << " degrees." << endl;
    }
    if (is_key_pressed(263)) {
        arcEnd = (arcEnd + 345) % 360;
        cout << "Arc goes from " << arcStart << " to " << arcEnd << " degrees." << endl;
    }

    if (is_key_pressed('X'))
        ask(ASK_WORDS);
    if (is_key_pressed('S'))
        ask(ASK_SCALE);
    if (is_key_pressed('Y'))
        ask(ASK_WIDTH);
    if (is_key_pressed('B'))
        ask(ASK_BORDER);
    if (is_key_pressed('F'))
        ask(ASK_FRAME);
    if (is_key_pressed('I'))
        ask(ASK_TINT);

    if (is_key_pressed('M')) {
        remember();
        mirror(canvas, true);
        show_message("Mirrored left-right.");
    }
    if (is_key_pressed('N')) {
        remember();
        mirror(canvas, false);
        show_message("Mirrored top-bottom.");
    }
    if (is_key_pressed('G')) {
        remember();
        grey(canvas);
        show_message("Grey.");
    }
    if (is_key_pressed('E')) {
        remember();
        red(canvas);
        show_message("Red filter.");
    }
    if (is_key_pressed('Z')) {
        tempPicture = canvas;
        canvas = backup;
        backup = tempPicture;
        show_message("Undo.");
    }
    if (is_key_pressed(261)) {
        remember();
        blank_canvas(canvas, 800, 600, palette[1]);
        show_message("New white picture.");
    }

    if (is_key_pressed(291)) {
        if (save_bmp(canvas, "output.bmp"))
            show_message("Saved as output.bmp");
        else
            show_message("Saving failed.");
    }
    if (is_key_pressed(292)) {
        remember();
        if (load_bmp(canvas, "input.bmp"))
            show_message("Loaded input.bmp");
        else {
            canvas = backup;
            show_message("Could not load input.bmp");
        }
    }
}

void draw_tool(Picture& img, int x, int y)
{
    if (tool == TOOL_LINE)
        shape(img, SHAPE_LINE, startX, startY, x, y, pen, arcStart, arcEnd);
    else if (tool == TOOL_RECTANGLE)
        shape(img, SHAPE_RECTANGLE, startX, startY, x, y, pen, arcStart, arcEnd);
    else if (tool == TOOL_CIRCLE)
        shape(img, SHAPE_CIRCLE, startX, startY, x, y, pen, arcStart, arcEnd);
    else if (tool == TOOL_TRIANGLE)
        shape(img, SHAPE_TRIANGLE, startX, startY, x, y, pen, arcStart, arcEnd);
    else if (tool == TOOL_ARC)
        shape(img, SHAPE_ARC, startX, startY, x, y, pen, arcStart, arcEnd);
    else if (tool == TOOL_CROP || tool == TOOL_READ) {
        Pen thin = { { 255, 0, 0 }, 1, false };
        rectangle(img, startX, startY, x, y, thin);
    }
}

void handle_mouse()
{
    Position mouse = get_mouse_pos();
    int x = mouse.x;
    int y = mouse.y;

    if (is_mouse_right_down()) {
        if (is_mouse_right_pressed()) {
            remember();
            lastX = x;
            lastY = y;
        }
        Pen eraser = { palette[1], pen.size * 3, true };
        line(canvas, lastX, lastY, x, y, eraser);
        lastX = x;
        lastY = y;
        return;
    }

    if (is_mouse_left_pressed()) {
        if (tool == TOOL_TEXT) {
            remember();
            text(canvas, typedWords, x, y, pen.size, pen.colour);
            tool = TOOL_PENCIL;
            return;
        }
        dragging = true;
        startX = x;
        startY = y;
        lastX = x;
        lastY = y;
        if (tool == TOOL_PENCIL)
            remember();
    }

    if (dragging && is_mouse_left_down()) {
        if (tool == TOOL_PENCIL) {
            line(canvas, lastX, lastY, x, y, pen);
            lastX = x;
            lastY = y;
        }
        return;
    }

    if (dragging && !is_mouse_left_down()) {
        dragging = false;
        if (tool == TOOL_CROP) {
            remember();
            if (crop(canvas, startX, startY, x, y))
                show_message("Cropped.");
            else
                canvas = backup;
        }
        else if (tool == TOOL_READ) {
            char answer[40];
            int found = read_digits(canvas, startX, startY, x, y, answer, 40);
            if (found == 0)
                show_message("No digits found.");
            else {
                char words[80] = "DIGITS: ";
                int n = 8;
                for (int i = 0; answer[i] != '\0'; i++) {
                    words[n] = answer[i];
                    n++;
                }
                words[n] = '\0';
                show_message(words);
            }
        }
        else if (tool != TOOL_PENCIL) {
            remember();
            draw_tool(canvas, x, y);
        }
    }
}

int main()
{
    blank_canvas(canvas, 800, 600, palette[1]);
    backup = canvas;

    cout << "PAINT  -  see the README for all controls." << endl;

    while (true) {
        if (asking == ASK_NOTHING) {
            handle_keys();
            handle_mouse();
        }
        else {
            bool enter;
            if (asking == ASK_WORDS)
                enter = read_text(typedWords, 40);
            else
                enter = read_number(typedNumber);
            if (enter)
                finish_question();
            if (is_key_pressed(256)) {
                asking = ASK_NOTHING;
                cout << "Cancelled." << endl;
            }
        }

        shown = canvas;
        if (dragging && tool != TOOL_PENCIL) {
            Position mouse = get_mouse_pos();
            draw_tool(shown, mouse.x, mouse.y);
        }
        if (asking != ASK_NOTHING)
            draw_prompt(shown);
        else if (get_time() < messageUntil) {
            Colour black = { 0, 0, 0 };
            Colour white = { 255, 255, 255 };
            Pen fill = { black, 1, true };
            rectangle(shown, 0, 0, shown.W - 1, 22, fill);
            text(shown, message, 4, 4, 2, white);
        }

        if (!display(shown, 60))
            break;
    }
    return 0;
}
