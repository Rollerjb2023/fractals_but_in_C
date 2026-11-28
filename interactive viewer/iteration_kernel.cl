// Brandon Roller, March 9, 2026
// Runs the iterations and coloring calculations on the GPU kernel

kernel void iterate(
    global unsigned long *out,          // 0
    const unsigned int width,           // 1
    const unsigned int height,          // 2
    const float z0_real,                // 3
    const float z0_imag,                // 4
    const unsigned long max_iterations, // 5
    const float center_real,            // 6
    const float center_imag,            // 7
    const float real_width,             // 8
    const float imaginary_height        // 9
)
{
    // Find current position
    unsigned int array_index = get_global_id(0);

    // Image coordinate
    unsigned int x = array_index % width;
    unsigned int y = array_index / width;
    
    // Complex coordinate
    float z_real = center_real - real_width/2.0 + x*real_width/width;
    float z_imag = -(center_imag + imaginary_height/2.0 - y*imaginary_height/height);

    /*Iteration-specific temporary coordinates, Mandelbrot*/
    float new_real = z0_real;
    float new_imag = z0_imag;

    /*Iteration-specific temporary coordinates, Julia
    float new_real = z_real;
    float new_imag = z_imag;*/

    // Compute iterations
    unsigned long iterations = 0L;
    while (iterations < max_iterations && new_real*new_real + new_imag*new_imag < 4)
    {
        float temp = new_real;

        /* Mandelbrot iteration*/
        new_real = new_real*new_real - new_imag*new_imag + z_real;
        new_imag = 2*temp*new_imag + z_imag;

        /* Burning Ship iteration
        new_real = new_real*new_real - new_imag*new_imag + z_real;
        new_imag = 2*fabs(temp*new_imag) +z_imag;*/


        /* Julia iteration
        new_real = new_real*new_real - new_imag*new_imag + z0_real;
        new_imag = 2*temp*new_imag + z0_imag;*/

        iterations++;
    }
    
    out[array_index] = iterations;
}