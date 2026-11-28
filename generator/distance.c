//
// Created by Brandon K Roller on 10/18/25.
// Displays a mandelbrot set (M-set) computed with the distance estimation algorithm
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
    void (*schemePtr)(double, double, sfUint8*, sfUint8*, sfUint8*, sfUint8*);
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
double distance_point
(
    const double z0_real, const double z0_imag,
    const double c_real, const double c_imag,
    const unsigned long max_iterations
)
{
    // Iteration-specific temporary coordinates
    double new_real = z0_real;
    double new_imag = z0_imag;

    double dz_real = 0.0;
    double dz_imag = 0.0;


    // Compute iterations
    unsigned long iterations = 0;
    while (iterations < max_iterations && new_real*new_real + new_imag*new_imag < 4)
    {
        const double temp_real = new_real;
        const double temp_imag = new_imag;

        new_real = new_real*new_real - new_imag*new_imag + c_real;
        new_imag = 2*temp_real*new_imag + c_imag;

        const double new_dz_real = 2*temp_real*dz_real - 2*temp_imag*dz_imag + 1;
        const double new_dz_imag = 2*temp_real*dz_imag + 2*temp_imag*dz_real;

        dz_real = new_dz_real;
        dz_imag = new_dz_imag;

        iterations++;
    }

    if (iterations >= max_iterations)
        return 0;

    double mod_z = sqrt(new_real*new_real+new_imag*new_imag);
    double mod_dz= sqrt(dz_real*dz_real+dz_imag*dz_imag);

    return 2 * mod_z * log(mod_z) / mod_dz;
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
void distance_pixel
(
    sfUint8* r, sfUint8* g, sfUint8* b, sfUint8* a,
    const unsigned int img_x, const unsigned int img_y, const unsigned int img_width, const unsigned int img_height,
    const double plane_width, const double plane_height, const double center_re, const double center_im,
    const double z0_re, const double z0_im,
    const unsigned long max_iterations, void (*schemePtr)(double, double, unsigned char*, unsigned char*, unsigned char*, unsigned char*)
)
{

    unsigned int running_r = 0;
    unsigned int running_g = 0;
    unsigned int running_b = 0;
    unsigned int running_a = 0;

    int antialias = 4;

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

            double distance = distance_point(z0_re, z0_im, z_real, z_imag, max_iterations);

            double plane_diagonal = sqrt(plane_width*plane_width+plane_height*plane_height);
            double pixel_diagonal = sqrt(img_width*img_width+img_height*img_height);

            // Calculate color and set RGBA values
            if (distance == 0)
            {
                temp_r = 0;
                temp_g = 0;
                temp_b = 0;
                temp_a = (sfUint8)255;
            }
            else
                schemePtr(distance, pixel_diagonal / plane_diagonal, &temp_r, &temp_g, &temp_b, &temp_a);

            running_r += temp_r;
            running_g += temp_g;
            running_b += temp_b;
            running_a += temp_a;
        }
    }

    *r = running_r / (antialias*antialias);
    *g = running_g / (antialias*antialias);
    *b = running_b / (antialias*antialias);
    *a = running_a / (antialias*antialias);
}


// TODO: Multithread with 8 threads.
void generate_array(sfUint8* arr, const Mandelbrot m)
{
    for (int x = 0; x < m.width; x++)
    {
        for (int y = 0; y < m.height; y++)
        {
            const unsigned int array_index = 4*x + 4*m.width*y;

            distance_pixel(
                &arr[array_index], &arr[array_index+1], &arr[array_index+2], &arr[array_index+3],
                x, y, m.width, m.height,
                m.real_width, m.imaginary_height, m.center_real, m.center_imag,
                m.z0_real, m.z0_imag, m.max_iterations, m.schemePtr
            );
        }
    }
}


int main()
{

    Mandelbrot m1 = {
        .width = 1000,
        .height = 1000,
        .max_iterations = 40000L,
        .z0_real = 0,
        .z0_imag = 0,
        .center_real = -1.2499955453324652,
        .center_imag = 0.008583909212691587,
        .real_width = 1.2E-4,
        .imaginary_height = 1.2E-4,
        .schemePtr = &distance_test
    };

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
        .schemePtr = &distance_test
    };

    Mandelbrot full = {
        .width = 300,
        .height = 300,
        .max_iterations = 4000L,
        .z0_real = 0.0,
        .z0_imag = 0,
        .center_real = 0,
        .center_imag = 0,
        .real_width = 4.5,
        .imaginary_height = 4.5,
        .schemePtr = &tanh_coloring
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
        .schemePtr = &snowflake
    };

    Mandelbrot set_to_generate = ice;  // This line is what determines which M-set to generate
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
    sfRenderWindow* window = sfRenderWindow_create(mode, "Mandelbrot Distance Estimation", sfResize | sfClose, NULL);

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