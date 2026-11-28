//
// Created by Brandon K Roller on 10/19/25.
// Displays a mandelbrot set (M-set) computed with the distance estimation and escape time algorithms
//

#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include <SFML/Graphics.h> // Install CSFML via homebrew
#include "coloring_utils.h"

typedef struct
{
    unsigned int width;
    unsigned int height;
    unsigned long max_iterations;  // Long because many iterations may be needed
    double z0_real;                // The constant z0, as in zn^2 + c. Set to 0+0i for the classic M-set
    double z0_imag;
    double center_real;            // Defines the slice of the complex plane displayed
    double center_imag;
    double real_width;
    double imaginary_height;
    void (*schemePtr)(unsigned long, unsigned long, double, double, sfUint8*, sfUint8*, sfUint8*, sfUint8*);
} Mandelbrot;


/**
 * Mandelbrot distance estimation algorithm
 * @param z0_real Mandelbrot initial value real component
 * @param z0_imag Mandelbrot initial value imaginary component
 * @param c_real Real component of point in question
 * @param c_imag Imaginary component of point in question
 * @param max_iterations The maximum iteration cutoff
 * @return The number of iterations before the point diverges
 */
void point
(
    const double z0_real, const double z0_imag,
    const double c_real, const double c_imag,
    const unsigned long max_iterations,
    unsigned long *iterations, double *distance
)
{
    // Iteration-specific temporary coordinates
    double new_real = z0_real;
    double new_imag = z0_imag;

    double dz_real = 0.0;
    double dz_imag = 0.0;


    // Compute iterations
    *iterations = 0;
    while (*iterations < max_iterations && new_real*new_real + new_imag*new_imag < 4)
    {

        const double temp_real = new_real;
        const double temp_imag = new_imag;

        //6th power mandelbrot
        /*
        new_real = pow(new_real, 6) - 15*pow(new_real, 4)*pow(new_imag, 2) + 15*pow(new_real, 2)*pow(new_imag, 4) - pow(new_imag,6) + c_real;
        new_imag = 6*pow(temp_real, 5)*new_imag - 20*pow(temp_real*new_imag, 3) + 6*temp_real*pow(new_imag, 5) + c_imag;

        const double new_dz_real = 6*dz_real*(pow(temp_real, 5)-10*pow(temp_real, 3)*pow(temp_imag,2)+5*temp_real*pow(temp_imag,4))
                        +6*dz_imag*(-5*pow(temp_real,4)*temp_imag+10*pow(temp_real,2)*pow(temp_imag,3)-pow(temp_imag,5))+1;

        const double new_dz_imag = 6*dz_real*(5*pow(temp_real, 4)*temp_imag-10*pow(temp_real, 2)*pow(temp_imag,3)+pow(temp_imag,5))
                        +6*dz_imag*(pow(temp_real,5)-10*pow(temp_real,3)*pow(temp_imag,2)+5*temp_real*pow(temp_imag,4));

        dz_real = new_dz_real;
        dz_imag = new_dz_imag;*/

        /* 2nd power mandelbrot */
        new_real = new_real*new_real - new_imag*new_imag + c_real;
        new_imag = 2*temp_real*new_imag + c_imag;

        const double new_dz_real = 2*temp_real*dz_real - 2*temp_imag*dz_imag + 1;
        const double new_dz_imag = 2*temp_real*dz_imag + 2*temp_imag*dz_real;

        dz_real = new_dz_real;
        dz_imag = new_dz_imag;

        *iterations = *iterations + 1;
    }

    if (*iterations >= max_iterations)
        *distance = 0;
    else
    {
        double mod_z = sqrt(new_real*new_real+new_imag*new_imag);
        double mod_dz= sqrt(dz_real*dz_real+dz_imag*dz_imag);
        *distance = 2 * mod_z * log(mod_z) / mod_dz;
    }
}


/**
 * Prepares to use the distance estimation algorithm to estimate distance from a pixel to the M-set.
 * Colors the point based on the result and the given coloring scheme
 * @param r pointer to the pixel red component
 * @param g pointer to the pixel green component
 * @param b pointer to the pixel blue component
 * @param a pointer to the pixel alpha component
 * @param img_x x position in image
 * @param img_y y position in image
 * @param img_width Pixel width of image
 * @param img_height Pixel height of image
 * @param plane_width Width of the slice of the complex plane
 * @param plane_height Height of the slice of the complex plane
 * @param center_re Real component of the center of the complex plane slice
 * @param center_im Imaginary component of the center of the complex plane slice
 * @param z0_re Mandelbrot initial value real component
 * @param z0_im Mandelbrot initial value imaginary component
 * @param max_iterations The escape time iteration cutoff
 * @param schemePtr A pointer to the coloring scheme function
 */
void pixel
(
    sfUint8* r, sfUint8* g, sfUint8* b, sfUint8* a,
    const unsigned int img_x, const unsigned int img_y, const unsigned int img_width, const unsigned int img_height,
    const double plane_width, const double plane_height, const double center_re, const double center_im,
    const double z0_re, const double z0_im,
    const unsigned long max_iterations,
    void (*schemePtr)(unsigned long, unsigned long, double, double, unsigned char*, unsigned char*, unsigned char*, unsigned char*)
)
{
    double running_r = 0;
    double running_g = 0;
    double running_b = 0;
    double running_a = 0;

    const int antialias = 4;
    // TODO: Try antialiasing by using a gaussian blur rather than an even average

    for (int x = 0; x < antialias; x++)
    {
        for (int y = 0; y < antialias; y++)
        {

            unsigned char temp_r = 0;
            unsigned char temp_g = 0;
            unsigned char temp_b = 0;
            unsigned char temp_a = 255;

            // Complex coordinate
            const double z_real = center_re - plane_width/2.0 + (img_x + (double)x/antialias)*plane_width/img_width;
            const double z_imag = center_im + plane_height/2.0 - (img_y + (double)y/antialias)*plane_height/img_height;

            double distance = 0;
            unsigned long iterations = 0;
            point(z0_re, z0_im, z_real, z_imag, max_iterations, &iterations, &distance);

            double plane_diagonal = sqrt(plane_width*plane_width+plane_height*plane_height);
            double pixel_diagonal = sqrt(img_width*img_width+img_height*img_height);

            // Calculate color and set RGBA values
            if (distance > 0)
                schemePtr(iterations, max_iterations, distance, pixel_diagonal / plane_diagonal, &temp_r, &temp_g, &temp_b, &temp_a);

            running_r += (double)temp_r / (antialias*antialias);
            running_g += (double)temp_g / (antialias*antialias);
            running_b += (double)temp_b / (antialias*antialias);
            running_a += (double)temp_a / (antialias*antialias);
        }
    }

    *r = (unsigned char)running_r;
    *g = (unsigned char)running_g;
    *b = (unsigned char)running_b;
    *a = (unsigned char)running_a;
}


// TODO: Multithread with 8 threads.
void generate_array(sfUint8* arr, const Mandelbrot m)
{
    for (int x = 0; x < m.width; x++)
    {
        for (int y = 0; y < m.height; y++)
        {
            const unsigned int array_index = 4*x + 4*m.width*y;

            pixel(
                &arr[array_index], &arr[array_index+1], &arr[array_index+2], &arr[array_index+3],
                x, y, m.width, m.height,
                m.real_width, m.imaginary_height, m.center_real, m.center_imag,
                m.z0_real, m.z0_imag, m.max_iterations, m.schemePtr
            );
        }
        if (x % (m.width/10) == 0)
            printf("%d%% complete\n", 100 * x/m.width);
    }
}


int main()
{

    //Mandelbrot(metallic_continuous, 9000, 1.5e-10, 1.5e-10, (1000, 1000), constant=0j, center=(-1.9403701300742568-0.00022788541389218153j), antialias=4)

    Mandelbrot bubble = {
        .width = 1000,
        .height = 1000,
        .max_iterations = 9000L,
        .z0_real = 0.0,
        .z0_imag = 0.0,
        .center_real = -1.9403701300742568,
        .center_imag = 0.00022788541389218153,
        .real_width = 1.5e-10,
        .imaginary_height = 1.5e-10,
        .schemePtr = &metallic_distance
    };

    Mandelbrot full = {
        .width = 1000,
        .height = 1000,
        .max_iterations = 1000L,
        .z0_real = 0.0,
        .z0_imag = 0.0,
        .center_real = 0,
        .center_imag = 0,
        .real_width = 4,
        .imaginary_height = 4,
        .schemePtr = &metallic_distance
    };

    Mandelbrot m1 = {
        .width = 1000,
        .height = 1000,
        .max_iterations = 30000L,
        .z0_real = 0,
        .z0_imag = 0,
        .center_real = -1.2499955453324652,
        .center_imag = 0.008583909212691587,
        .real_width = 1.2E-4,
        .imaginary_height = 1.2E-4,
        .schemePtr = &red_green_blue_distance
    };

    Mandelbrot sixth = {
        .width = 1000,
        .height = 1000,
        .max_iterations = 6500L,
        .z0_real = 0.0,
        .z0_imag = 0.0,
        .center_real = -0.53148981744,
        .center_imag = -0.442656645955,
        .real_width = 1.5e-11,
        .imaginary_height = 1.5e-11,
        .schemePtr = &metallic_distance
    };

    Mandelbrot ice = {
        .width = 1000,
        .height = 1000,
        .max_iterations = 35000L,
        .z0_real = 0.0,
        .z0_imag = 0.0,
        .center_real = 0.44363346912496104, // 0.44363346912497104
        .center_imag = 0.3720366505924777,
        .real_width = 1e-13,
        .imaginary_height = 1e-13,
        .schemePtr = &frostbite_white_background
    };

    Mandelbrot bow = {
        .width = 1500,
        .height = 1000,
        .max_iterations = 45000L,
        .z0_real = 0.0,
        .z0_imag = 0.0,
        .center_real = -1.2628068959606353, // 0.44363346912497104
        .center_imag = 0.04434034596943093,
        .real_width = 0.6 * 1.5e-7,
        .imaginary_height = 0.6 * 1e-7,
        .schemePtr = &rainbow_glow
    };

    Mandelbrot seahorse = {
        .width = 1500,
        .height = 1000,
        .max_iterations = 3000L,
        .z0_real = 0.0,
        .z0_imag = 0.0,
        .center_real = -0.7481453542563500, // 0.44363346912497104
        .center_imag = 0.07167098340741296,
        .real_width = 0.4*1.5e-3,
        .imaginary_height = 0.4e-3,
        .schemePtr = &frostbite_white_background
    };

    Mandelbrot probably_a_video = {
        .width = 1500,
        .height = 1000,
        .max_iterations = 12000L,
        .z0_real = 0.0,
        .z0_imag = 0.0,
        .center_real = -0.20377597154106466,
        .center_imag =  0.6742027991613969,
        .real_width = 0.12*1.5e-10,
        .imaginary_height = 0.12e-10,
        .schemePtr = &rainbow_glow
    };

    Mandelbrot sin_test = {
        .width = 1500,
        .height = 1000,
        .max_iterations = 220000L,
        .z0_real = 0.0,
        .z0_imag = 0.0,
        .center_real = 0.25015028612688184,
        .center_imag = 0.0000029329094104468822,
        .real_width = 0.1*1.5e-6,
        .imaginary_height = 0.1e-6,
        .schemePtr = &sine_distance
    };

    Mandelbrot curtain = {
        .width = 500,
        .height = 500,
        .max_iterations = 5000L,
        .z0_real = 0.0,
        .z0_imag = 0.0,
        .center_real = -1.749110836862991753, // 0.44363346912497104
        .center_imag = 0.000352413912030417,
        .real_width = 1e-6,
        .imaginary_height = 1e-6,
        .schemePtr = &frostbite_white_background
    };

    Mandelbrot set_to_generate = curtain;  // This line is what determines which M-set to generate
    size_t count = set_to_generate.width * set_to_generate.height;

    // Array of RGBA values, 4 unsigned 8bit ints (sfUint8) per pixel
    sfUint8* pixel_array = malloc(count*4*sizeof(sfUint8));
    if (!pixel_array)
    {
        printf("Pixel array memory allocation failed.\n");
        return 1;
    }

    generate_array(pixel_array, set_to_generate);

    sfVideoMode mode = {set_to_generate.width, set_to_generate.height, 32};
    sfRenderWindow* window = sfRenderWindow_create(mode, "Mandelbrot Distance Estimation and Escape Time", sfResize | sfClose, NULL);

    sfTexture* texture = sfTexture_create(set_to_generate.width, set_to_generate.height);
    sfTexture_updateFromPixels(texture, pixel_array, set_to_generate.width, set_to_generate.height, 0, 0);

    // Create a sprite to display the texture
    sfSprite* sprite = sfSprite_create();
    sfSprite_setTexture(sprite, texture, sfTrue);

    while (sfRenderWindow_isOpen(window)) {
        sfEvent event;
        while (sfRenderWindow_pollEvent(window, &event)) {
            if (event.type == sfEvtClosed)
                sfRenderWindow_close(window);
        }

        sfRenderWindow_clear(window, sfBlack);
        sfRenderWindow_drawSprite(window, sprite, NULL);
        sfRenderWindow_display(window);
    }

    sfSprite_destroy(sprite);
    sfTexture_destroy(texture);
    sfRenderWindow_destroy(window);

    // Draws an image using the RGBA pixel array
    sfImage* image = sfImage_createFromPixels(set_to_generate.width, set_to_generate.height, pixel_array);

    if (image == NULL)
    {
        printf("Image allocation failed.");
        return 10;
    }

    sfImage_saveToFile(image, "latest_image.png");
    sfImage_destroy(image);

    free(pixel_array);
    return 0;
}