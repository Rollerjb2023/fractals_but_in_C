// Brandon Roller, March 9, 2026
// Takes an array of iterations and returns an array of corresponding RGBA values


/*
* Utilities
*/


float linear_interpolate_int(unsigned int x1, unsigned int y1, unsigned int x2, unsigned int y2, unsigned int x)
{
    // Cast each value from unsigned to float to prevent underflow and integer division
    float val = ((float)y2-(float)y1) / ((float)x2-(float)x1) * ((float)x-(float)x1) + y1;
    return (unsigned char)val;
}

float linear_interpolate_float(float x1, float y1, float x2, float y2, float x)
{
    float val = (y2-y1) / (x2-x1) * (x-x1) + y1;
    return (unsigned char)val;
}

void hsl_to_rgb(float h, float s, float l, unsigned char* r, unsigned char* g, unsigned char* b)
{
    float c = (1 - fabs(2*l-1)) * s;
    float q = h / 60.0;
    float q_mod_2 = q - 2 * floor(q/2);
    float x = c * (1 - fabs(q_mod_2 - 1));
    float m = l - c/2;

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
* Coloring functions
*/


void binary(
    const unsigned long iterations,
    const unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
)
{
        *red = 255;
        *green = 255;
        *blue = 255;
        *alpha = 255;
}

void log_gray(
    const unsigned long iterations, 
    const unsigned long max_iterations, 
    unsigned char *red, 
    unsigned char *green, 
    unsigned char *blue, 
    unsigned char *alpha
)
{
    unsigned char shade = (unsigned char)(255.0f*log((float)iterations + 1)/log((float)max_iterations));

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

    float i = (float)(iterations);
    float mi = (float)(max_iterations);

    float r;
    if (i <= max_iterations / 4)
    {
		r = 30 + (-16.0*(255-30) * i * i) / (mi*mi)
             + 8.0*(255-30) *i / mi;

		//r = (-4080.0 * i * i) / (mi*mi)
        //     + 2040.0 *i / mi;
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

    float r,g,b;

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

    unsigned int it = iterations % 600;

    float r,g,b;

    // Light blue to sky blue
    if (it < 100)
    {
        r = linear_interpolate_int(0, 86, 100, 0, it);
        g = linear_interpolate_int(0, 228, 100, 155,it);
        b = linear_interpolate_int(0, 244, 100, 212, it);
    }

    // sky blue to just blue
    else if (it < 200)
    {
        r = linear_interpolate_int(100, 0, 200, 16, it);
        g = linear_interpolate_int(100, 155, 200, 48, it);
        b = linear_interpolate_int(100, 212, 200, 244, it);
    }

    // just blue to cyan
    else if (it < 300)
    {
        r = linear_interpolate_int(200, 16, 300, 0, it);
        g = linear_interpolate_int(200, 48, 300, 62, it);
        b = linear_interpolate_int(200, 244, 300, 85, it);
    }

    // cyan to blue-green
    else if (it < 400)
    {
        r = linear_interpolate_int(300, 0, 400, 45, it);
        g = linear_interpolate_int(300, 62, 400, 129, it);
        b = linear_interpolate_int(300, 85, 400, 127, it);
    }

    // blue-green to middle blue
    else if (it < 500)
    {
        r = linear_interpolate_int(400, 45, 500, 69, it);
        g = linear_interpolate_int(400, 129, 500, 131, it);
        b = linear_interpolate_int(400, 127, 500, 234, it);
    }

    // middle blue back to light blue
    else
    {
        r = linear_interpolate_int(500, 69, 600, 86, it);
        g = linear_interpolate_int(500, 131, 600, 228, it);
        b = linear_interpolate_int(500, 234, 600, 244, it);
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

    float hue = (float)(iterations % 360);

    hsl_to_rgb(hue, 1.0, .5, red, green, blue);
}

void sine_coloring(unsigned long iterations, unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
)
{

	float r_freq = M_PI_F / 300.0;
	float r_phase = .0;

	float g_freq = M_PI_F/325.0;
	float g_phase = 2.0 * M_PI_F / 3.0;

	float b_freq = M_PI_F/350.0;
	float b_phase = 4.0 * M_PI_F / 3.0;

	*red = (unsigned char)(255 * sin(r_freq * iterations + r_phase) * sin(r_freq * iterations + r_phase));
	*green = (unsigned char)(255 * sin(g_freq * iterations + g_phase) * sin(g_freq * iterations + g_phase));
	*blue = (unsigned char)(255 * sin(b_freq * iterations + b_phase) * sin(b_freq * iterations + b_phase));
	//*alpha = 255;
}


/*
* Kernel main function
*/


kernel void color(
    global unsigned long *iter_array,
    global unsigned char *pixel_array,
    const unsigned long max_iterations,
    const unsigned char scheme
)
{
    int array_index = get_global_id(0);
    unsigned long iterations = iter_array[array_index];

    unsigned char r, g, b, a;

    if (iterations >= max_iterations)
    {
        r = 0;
        g = 0;
        b = 0;
        a = 0;
    }
    else
    {
        switch (scheme)
        {
            case 1:
                binary(iterations, max_iterations, &r, &g, &b, &a);
                break;
            case 2:
                log_gray(iterations, max_iterations, &r, &g, &b, &a);
                break;
            case 3:
                red_green_blue(iterations, max_iterations, &r, &g, &b, &a);
                break;
            case 4:
                metallic_continuous(iterations, max_iterations, &r, &g, &b, &a);
                break;
            case 5:
                frostbite(iterations, max_iterations, &r, &g, &b, &a);
                break;
            case 6:
                rainbow(iterations, max_iterations, &r, &g, &b, &a);
                break;
			case 7:
				sine_coloring(iterations, max_iterations, &r, &g, &b, &a);
                break;
            default:
                binary(iterations, max_iterations, &r, &g, &b, &a);
                break;
        }
    }

    pixel_array[4*array_index] = r;
    pixel_array[4*array_index+1] = g;
    pixel_array[4*array_index+2] = b;
    pixel_array[4*array_index+3] = a;
}