//
// Created by Brandon K Roller on 10/18/25.
//

#include <math.h>
#include <stdio.h>

/*
 * Helper functions
 */

double linear_interpolate_int(unsigned int x1, unsigned int y1, unsigned int x2, unsigned int y2, unsigned int x)
{
    // Cast each value from unsigned to double to prevent underflow and integer division
    double val = ((double)y2-(double)y1) / ((double)x2-(double)x1) * ((double)x-(double)x1) + y1;
    return (unsigned char)val;
}

double linear_interpolate_double(double x1, double y1, double x2, double y2, double x)
{
    double val = (y2-y1) / (x2-x1) * (x-x1) + y1;
    return (unsigned char)val;
}

void hsl_to_rgb(double h, double s, double l, unsigned char* r, unsigned char* g, unsigned char* b)
{
    double c = (1 - fabs(2*l-1)) * s;
    double q = h / 60.0;
    double q_mod_2 = q - 2 * floor(q/2);
    double x = c * (1 - fabs(q_mod_2 - 1));
    double m = l - c/2;

    if (h < 60)
    {
        *r = (unsigned char)((c+m)*255);
        *g = (unsigned char)((x+m)*255);
        *b = 0;
    }
    else if (h < 120)
    {
        *r = (unsigned char)((x+m)*255);
        *g = (unsigned char)((c+m)*255);
        *b = 0;
    }
    else if (h < 180)
    {
        *r = 0;
        *g = (unsigned char)((c+m)*255);
        *b = (unsigned char)((x+m)*255);
    }
    else if (h < 240)
    {
        *r = 0;
        *g = (unsigned char)((x+m)*255);
        *b = (unsigned char)((c+m)*255);
    }
    else if (h < 300)
    {
        *r = (unsigned char)((x+m)*255);
        *g = 0;
        *b = (unsigned char)((c+m)*255);
    }
    else
    {
        *r = (unsigned char)((c+m)*255);
        *g = 0;
        *b = (unsigned char)((x+m)*255);
    }
}

/*
 * Pure escape time coloring
 */

void log_gray(
    const unsigned long iterations,
    const unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
)
{
    const unsigned char shade = (unsigned char)(255.0f*log((float)iterations + 1)/log((float)max_iterations));

    *red = shade;
    *green = shade;
    *blue = shade;
    *alpha = 255;
}

void red_green_blue(const unsigned long iterations,
    const unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha)
{

    const float i = (float)(iterations);
    const float mi = (float)(max_iterations);

    float r;
    if (i <= max_iterations / 4)
    {
        r = (-4080.0 * i * i) / (mi*mi)
             + 2040.0 *i / mi;
    }
    else
    {
        float x = (i - 0.25 * mi) / (0.1 * mi);
        r = 255 * exp(-x*x);
    }
    *red = (unsigned char)(r);

    float x = (i - 0.5 * mi) / (0.25 * mi);
    *green = (unsigned char)(255 * exp(-x*x));

    *blue = (unsigned char)(255.0 / (1 + exp(-10.0 / mi * (i - mi / 2.0))));

    *alpha = 255;
}


void metallic_continuous(unsigned long iterations, unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
)
{
    //Linear gradients
    unsigned int it = iterations % 900;

    double r,g,b;

    // White to yellow

    if (it < 100)
    {
        r = 255;
        g = linear_interpolate_int(0, 255, 100, 221,it);
        b = linear_interpolate_int(0, 255, 100, 0, it);
    }

    // Yellow to Orange
    else if (it < 200)
    {
        r = 255;
        g = linear_interpolate_int(100, 221, 200, 139, it);
        b = 0;
    }

    // Orange to Gray
    else if (it < 300)
    {
        r = linear_interpolate_int(200, 255, 300, 77, it);
        g = linear_interpolate_int(200, 139, 300, 77, it);
        b = linear_interpolate_int(200, 0, 300, 77, it);
    }

    // Gray to Blue
    else if (it < 400)
    {
        r = linear_interpolate_int(300, 77, 400, 31, it);
        g = 77;
        b = linear_interpolate_int(300, 77, 400, 255, it);
    }

    // Gray to cyan
    else if (it < 500)
    {
        r = linear_interpolate_int(400, 31, 500, 3, it);
        g = linear_interpolate_int(400, 77, 500, 170, it);
        b = linear_interpolate_int(400, 255, 500, 152, it);
    }

    // Cyan to purple
    else if (it < 600)
    {
        r = linear_interpolate_int(500, 3, 600, 116, it);
        g = linear_interpolate_int(500, 170, 600, 26, it);
        b = linear_interpolate_int(500, 152, 600, 127, it);
    }

    // Purple to salmon
    else if (it < 700)
    {
        r = linear_interpolate_int(600, 116, 700, 232, it);
        g = linear_interpolate_int(600, 26, 700, 91, it);
        b = linear_interpolate_int(600, 127, 700, 80, it);
    }

    // Salmon to pink
    else if (it < 800)
    {
        r = linear_interpolate_int(700, 232, 800, 255, it);
        g = linear_interpolate_int(700, 91, 800, 117, it);
        b = linear_interpolate_int(700, 80, 800, 230, it);
    }

    // Pink to white
    else
    {
        r = 255;
        g = linear_interpolate_int(800, 117, 900, 255, it);
        b = linear_interpolate_int(800, 230, 900, 255 ,it);
    }

    // Only cast here — after full calculation
    *red = (unsigned char)(r + 0.5);
    *green = (unsigned char)(g + 0.5);
    *blue = (unsigned char)(b + 0.5);
    *alpha = 255;
}


void frostbite(unsigned long iterations, unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
)
{

    // palet rotation
    iterations += 1150L;

    unsigned int length = 1200; // How many iterations before the colors repeat

    unsigned int it = iterations % length;

    double r,g,b;

    // Light blue to sky blue
    if (it < length / 6 )
    {
        r = linear_interpolate_int(0, 76, length / 6, 0, it);
        g = linear_interpolate_int(0, 218, length / 6, 155,it);
        b = linear_interpolate_int(0, 234, length / 6, 212, it);
    }

    // sky blue to just blue
    else if (it < length * 2/ 6)
    {
        r = linear_interpolate_int(length / 6, 0, length * 2/ 6, 16, it);
        g = linear_interpolate_int(length / 6, 155, length * 2/ 6, 48, it);
        b = linear_interpolate_int(length / 6, 212, length * 2/ 6, 244, it);
    }

    // just blue to cyan
    else if (it < length * 3 / 6)
    {
        r = linear_interpolate_int(length * 2/ 6, 16, length * 3 / 6, 0, it);
        g = linear_interpolate_int(length * 2/ 6, 48, length * 3 / 6, 62, it);
        b = linear_interpolate_int(length * 2/ 6, 244, length * 3 / 6, 85, it);
    }

    // cyan to blue-green
    else if (it < length * 4 / 6)
    {
        r = linear_interpolate_int(length * 3 / 6, 0, length * 4 / 6, 45, it);
        g = linear_interpolate_int(length * 3 / 6, 62, length * 4 / 6, 129, it);
        b = linear_interpolate_int(length * 3 / 6, 85, length * 4 / 6, 127, it);
    }

    // blue-green to middle blue
    else if (it < length * 5 / 6)
    {
        r = linear_interpolate_int(length * 4 / 6, 45, length * 5 / 6, 69, it);
        g = linear_interpolate_int(length * 4 / 6, 129, length * 5 / 6, 131, it);
        b = linear_interpolate_int(length * 4 / 6, 127, length * 5 / 6, 234, it);
    }

    // middle blue back to light blue
    else
    {
        r = linear_interpolate_int(length * 5 / 6, 69, length, 76, it);
        g = linear_interpolate_int(length * 5 / 6, 131, length, 218, it);
        b = linear_interpolate_int(length * 5 / 6, 234, length, 234, it);
    }

    // Only cast here — after full calculation
    *red = (unsigned char)(r + 0.5);
    *green = (unsigned char)(g + 0.5);
    *blue = (unsigned char)(b + 0.5);
    *alpha = 255;
}


void rainbow(unsigned long iterations, unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
)
{
    *alpha = 255;

    double hue = (int)((iterations+300) % 1080) / 3.0;

    hsl_to_rgb(hue, 0.9, 0.6, red, green, blue);
}

void sine_coloring(unsigned long iterations, unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
)
{

    double r_freq = M_PI / 250.0;
    double r_phase = .0;

    double g_freq = M_PI/270.0;
    double g_phase = 2.0 * M_PI / 3.0;

    double b_freq = M_PI/290.0;
    double b_phase = 4.0 * M_PI / 3.0;

    *red = (unsigned char)(255 * sin(r_freq * iterations + r_phase) * sin(r_freq * iterations + r_phase));
    *green = (unsigned char)(255 * sin(g_freq * iterations + g_phase) * sin(g_freq * iterations + g_phase));
    *blue = (unsigned char)(255 * sin(b_freq * iterations + b_phase) * sin(b_freq * iterations + b_phase));
    *alpha = 255;
}

/*
 * Pure distance estimation
 */
void distance_test(double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
    )
{

    double d = exp(-0.5 * distance * scale);

    /*red = (unsigned char)(d*255);
    *green = (unsigned char)(d*255);
    *blue = (unsigned char)(d*255);
    *alpha = 255;*/

    // Gradient from gold to white (255, 173, 0)->(255, 255, 255)
    *red = 255 - (unsigned char)(d*3);
    *green = 255 - (unsigned char)(d*69);
    *blue = 255 - (unsigned char)(d*252);
    *alpha = 255;
}

void tanh_coloring(double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
    )
{
    const unsigned char shade = 255 - (unsigned char)(255 * tanh(distance * scale));

    *red = shade;
    *green = shade;
    *blue = shade;
    *alpha = 255;
}

void snowflake(double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
    )
{

    /*
     * Palet 1
     * Edge: (215, 244, 255)
     * Middle: (97, 157, 185)
     * Background: (19, 29, 50)
     *
     * Palet 2
     * Edge: (200, 234, 255)
     * Middle: (76, 127, 185)
     * Background: (19, 29, 50)
     *
     * Palet 3
     * Edge: (255, 255, 255)
     * Middle: (176, 227, 255)
     * Background: (19, 29, 50)
     *
     */

    double scaled_distance = distance*scale;
    double midpoint = 0.2;

    if (scaled_distance > 1)
    {
        double d = exp(-0.6 * scaled_distance + 0.6);
        *red = (unsigned char)(236*d) + 19;
        *green = (unsigned char)(226*d) + 29;
        *blue = (unsigned char)(205*d) + 50;
    }
    else if (midpoint < scaled_distance && scaled_distance <= 1)
    {
        *red = (unsigned char)linear_interpolate_double(midpoint, 136, 1, 255, scaled_distance);
        *green = (unsigned char)linear_interpolate_double(midpoint, 230, 1, 255, scaled_distance);
        *blue = (unsigned char)linear_interpolate_double(midpoint, 255, 1, 255, scaled_distance);
    }
    else
    {
        *red = (unsigned char)linear_interpolate_double(0.0, 44, midpoint, 136, scaled_distance);
        *green = (unsigned char)linear_interpolate_double(0.0, 91, midpoint, 230, scaled_distance);
        *blue = (unsigned char)linear_interpolate_double(0.0, 112, midpoint, 255, scaled_distance);
    }
    *alpha = 255;

    /*
    //double d = exp(-0.5 * distance * scale) * distance * scale;
    double d1 = 1/0.7 * exp(-0.9 * distance * scale) * distance*distance * scale*scale;
    double d2 = exp(-0.9 * distance * scale);

    // Gradient from white to dark blue
    *red = (unsigned char)(196*d1 + 77*d2) + 19;
    *green = (unsigned char)(215*d1 + 128*d2) + 29;

    double b = 215*d1 + 145*d2 + 40;
    if (b > 255)
        printf("overflow: %f, %f, %f\n", b, d1, d2);

    *blue = (unsigned char)(215*d1 + 145*d2) + 40;
    */

}


/*
 * Combined distance and escape time
 */
void metallic_distance(unsigned long iterations, unsigned long max_iterations, double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
)
{

    metallic_continuous(iterations, max_iterations, red, green, blue, alpha);

    // Brightness exponential decay with distance
    double d = 0.85*exp(-0.5 * distance * scale) + .15;

    *red = (unsigned char)(*red*d);
    *green = (unsigned char)(*green*d);
    *blue = (unsigned char)(*blue*d);
    *alpha = 255;
}

void red_green_blue_distance(unsigned long iterations, unsigned long max_iterations, double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
)
{
    red_green_blue(iterations, max_iterations, red, green, blue, alpha);

    // Brightness exponential decay with distance
    double d = 0.85*exp(-0.5 * distance * scale) + .15;

    *red = (unsigned char)(*red*d);
    *green = (unsigned char)(*green*d);
    *blue = (unsigned char)(*blue*d);
    *alpha = 255;
}


void frostbite_white_background(unsigned long iterations, unsigned long max_iterations, double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
)
{

    frostbite(iterations, max_iterations, red, green, blue, alpha);

    // Brightness exponential decay with distance
    const double d = exp(-0.5 * distance * scale);

    *red = (unsigned char)((*red-255)*d + 255);
    *green = (unsigned char)((*green-255)*d + 255);
    *blue = (unsigned char)((*blue-255)*d + 255);
    *alpha = 255;
}


void rainbow_glow(unsigned long iterations, unsigned long max_iterations, double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
)
{

    rainbow(iterations, max_iterations, red, green, blue, alpha);

    // Brightness exponential decay with distance
    double d = exp(-2 * distance * scale);

    *red = (unsigned char)(*red*d);
    *green = (unsigned char)(*green*d);
    *blue = (unsigned char)(*blue*d);
    *alpha = 255;
}

void sine_distance(unsigned long iterations, unsigned long max_iterations, double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
)
{

    sine_coloring(iterations, max_iterations, red, green, blue, alpha);

    // Brightness exponential decay with distance
    double d = cos(iterations * M_PI/8.0)*cos(iterations * M_PI/8.0);

    *red = (unsigned char)(*red*d);
    *green = (unsigned char)(*green*d);
    *blue = (unsigned char)(*blue*d);
    *alpha = 255;
}
