// Roll number: 25023 

#ifndef PICTURE_H
#define PICTURE_H

struct Picture {
    unsigned char pic[1000][1000][3];
    int W;
    int H;
};


struct Colour {
	int r;
	int g;
	int b;
};

struct Pen {
	Colour colour;
	int size;            
	bool filled;          
};

enum ShapeType {
	SHAPE_LINE,
	SHAPE_RECTANGLE,
	SHAPE_CIRCLE,
	SHAPE_TRIANGLE,
	SHAPE_ARC
};


bool load_bmp(Picture& img, const char* filename);
bool save_bmp(Picture& img, const char* filename);
void blank_canvas(Picture& img, int width, int height, Colour colour);

void set_pixel(Picture& img, int x, int y, Colour colour);
void line(Picture& img, int x1, int y1, int x2, int y2, Pen pen);
void rectangle(Picture& img, int x1, int y1, int x2, int y2, Pen pen);
void circle(Picture& img, int cx, int cy, int radius, Pen pen);
void triangle(Picture& img, int x1, int y1, int x2, int y2, int x3, int y3, Pen pen);
void arc(Picture& img, int cx, int cy, int radius, int startDegrees, int endDegrees, Pen pen);
void shape(Picture& img, ShapeType type, int x1, int y1, int x2, int y2,
           Pen pen, int arcStart, int arcEnd);

void stretch(Picture& img, int newWidth, int newHeight);
void scale(Picture& img, int percent);
bool crop(Picture& img, int x1, int y1, int x2, int y2);
void border(Picture& img, int thickness, Colour colour);
void frame(Picture& img, int thickness, Colour colour);
void mirror(Picture& img, bool leftRight);
void tint(Picture& img, Colour colour, int percent);
void grey(Picture& img);
void red(Picture& img);

void text(Picture& img, const char* words, int x, int y, int size, Colour colour);
int read_digits(Picture& img, int x1, int y1, int x2, int y2, char answer[], int maxLength);

bool read_number(int& number);
bool read_text(char buffer[], int maxLength);

#endif 
