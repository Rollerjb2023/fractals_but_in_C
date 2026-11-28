//
// Created by Brandon K Roller on 3/11/26.
// Tests using mouse events to navigate a CSFML window
// Uses GPU acceleration
//


#include <SFML/Graphics.h>
#include <stdio.h>
#include <math.h>
#include <OpenCL/opencl.h>


// TODO: Use 2D arrays
// TODO: Consistent doc strings
// TODO: Consistent pointer convention


/**
 * Mandelbrot struct, stores fractal and image information
 */
typedef struct
{
    unsigned int image_width;
    unsigned int image_height;
    unsigned long max_iterations;       // Long because many iterations may be needed
    const float z0_real;                // The constant z0, as in zn^2 + c. Set to 0+0i for the classic M-set
    const float z0_imag;
    float center_real;                  // Defines the slice of the complex plane displayed
    float center_imag;
    float plane_width;
    float plane_height;
    unsigned char coloring_scheme;
} Mandelbrot;


/**
 * GPU struct, stores GPU resources
 */
typedef struct {
    cl_device_id id;
    cl_context context;
    cl_command_queue queue;
    cl_program iteration_program;
    cl_program color_program;
    cl_mem iteration_buffer;
    cl_mem pixel_buffer;
    cl_kernel iteration_kernel;
    cl_kernel color_kernel;
} GPU;


/**
 * Closes GPU resources
 * @param gpu The GPU to close
 */
void close_gpu(const GPU* gpu)
{
    if (gpu->iteration_kernel)  clReleaseKernel(gpu->iteration_kernel);
    if (gpu->color_kernel)      clReleaseKernel(gpu->color_kernel);
    if (gpu->iteration_buffer)  clReleaseMemObject(gpu->iteration_buffer);
    if (gpu->pixel_buffer)      clReleaseMemObject(gpu->pixel_buffer);
    if (gpu->iteration_program) clReleaseProgram(gpu->iteration_program);
    if (gpu->color_program)     clReleaseProgram(gpu->color_program);
    if (gpu->queue)             clReleaseCommandQueue(gpu->queue);
    if (gpu->context)           clReleaseContext(gpu->context);
  //if (gpu->id)                clReleaseDevice(gpu->id);        ChatGPT says that it's safest to remove this line.
}

/**
 * Helper function that Creates a cl_program from a given file pointer
 * Puts the program at the given clProgram pointer
 * @param fp Pointer to a FILE in read mode
 * @param kernel_code Pointer to a char where the kernel code will be sent
 */
int read_cl_file(FILE *fp, char **kernel_code)
{
    // Reading the coloring kernel code to a char array
    if (fp == NULL)
    {
        printf("The given kernel file is null. Is it in the same directory as this executable?");
        return -1;
    }

    fseek(fp, 0, SEEK_END);
    const long file_size = ftell(fp);
    rewind(fp);
    *kernel_code = malloc(file_size + 1); // +1 for null terminator
    if (*kernel_code == NULL) {
        printf("Failed to allocate memory for the given kernel code.");
        fclose(fp);
        return -1;
    }

    const size_t source_size = fread(*kernel_code, 1, file_size, fp);
    fclose(fp);
    (*kernel_code)[source_size] = '\0';  // Ensure null-termination

    return 0;
}


/**
 * Initialized the GPU for usage, fills a given GPU struct with the opened resources
 * @param gpu A pointer to an empty GPU struct
 * @param count The number of pixels in the image the GPU will compute
 */
int initialize_gpu(GPU *gpu, const size_t count)
{

    // Stores error/success codes when opening GPU resources
    cl_int result;

    // Retrieves the GPU ID and establishes a context
    result = clGetDeviceIDs(NULL, CL_DEVICE_TYPE_GPU, 1, &gpu->id, NULL);
    if (result != CL_SUCCESS)
    {
        printf("An error occurred finding the GPU device id.\n");
        close_gpu(gpu);
        return 1;
    }
    gpu->context = clCreateContext(NULL, 1, &gpu->id, NULL, NULL, &result);
    if (result != CL_SUCCESS)
    {
        printf("An error occurred creating the GPU context.\n");
        close_gpu(gpu);
        return 2;
    }

    // Sets up the command queue
    gpu->queue = clCreateCommandQueue(
        gpu->context, gpu->id, 0, &result
    );
    if (result != CL_SUCCESS)
    {
        printf("An error occurred creating the command queue.\n");
        close_gpu(gpu);
        return 2;
    }

    // Reading the kernel code to a char array and creating the programs
    FILE *iteration_fp = fopen("iteration_kernel.cl", "r");
    char *iteration_code = NULL;
    if (read_cl_file(iteration_fp, &iteration_code) != 0)
    {
        printf(" (iteration_kernel)");
        close_gpu(gpu);
        free(iteration_code);
        return 3;
    }
    gpu->iteration_program = clCreateProgramWithSource(gpu->context, 1, (const char *[]) {iteration_code}, NULL, &result);
    free(iteration_code);
    if (result != CL_SUCCESS)
    {
        printf("An error occurred creating the program.");
        close_gpu(gpu);
        return 4;
    }

    FILE *coloring_fp = fopen("coloring_kernel.cl", "r");
    char *color_code = NULL;
    if (read_cl_file(coloring_fp, &color_code) != 0)
    {
        printf(" (coloring_kernel)");
        close_gpu(gpu);
        free(color_code);
        return 3;
    }
    gpu->color_program = clCreateProgramWithSource(gpu->context, 1, (const char *[]) {color_code}, NULL, &result);
    free(color_code);
    if (result != CL_SUCCESS)
    {
        printf("An error occurred creating the program.");
        close_gpu(gpu);
        return 4;
    }

    // Building the programs
    result = clBuildProgram(gpu->iteration_program, 0, NULL, NULL, NULL, NULL);
    if (result != CL_SUCCESS)
    {
        printf("An error occurred building the iteration program: %d\n", result);

        size_t log_size;
        clGetProgramBuildInfo(gpu->iteration_program, gpu->id, CL_PROGRAM_BUILD_LOG, 0, NULL, &log_size);
        char *log = malloc(log_size);
        clGetProgramBuildInfo(gpu->iteration_program, gpu->id, CL_PROGRAM_BUILD_LOG, log_size, log, NULL);
        printf("Build Log:\n%s\n", log);
        free(log);

        close_gpu(gpu);
        return 5;
    }

    result = clBuildProgram(gpu->color_program, 0, NULL, NULL, NULL, NULL);
    if (result != CL_SUCCESS)
    {
        printf("An error occurred building the iteration program: %d\n", result);

        size_t log_size;
        clGetProgramBuildInfo(gpu->color_program, gpu->id, CL_PROGRAM_BUILD_LOG, 0, NULL, &log_size);
        char *log = malloc(log_size);
        clGetProgramBuildInfo(gpu->color_program, gpu->id, CL_PROGRAM_BUILD_LOG, log_size, log, NULL);
        printf("Build Log:\n%s\n", log);
        free(log);

        close_gpu(gpu);
        return 5;
    }

    // Creating the buffers
    gpu->iteration_buffer = clCreateBuffer(
        gpu->context, CL_MEM_WRITE_ONLY, count*sizeof(unsigned long),
        NULL, &result
    );
    if (result != CL_SUCCESS)
    {
        printf("Error creating the iteration buffer: %d\n", result);
        close_gpu(gpu);
        return 6;
    }

    gpu->pixel_buffer = clCreateBuffer(
        gpu->context, CL_MEM_WRITE_ONLY, 4*count*sizeof(unsigned long),
        NULL, &result
    );
    if (result != CL_SUCCESS)
    {
        printf("Error creating the pixel buffer: %d\n", result);
        close_gpu(gpu);
        return 6;
    }


    // Creating the kernels
    gpu->iteration_kernel = clCreateKernel(
        gpu->iteration_program, "iterate", &result
    );
    if (result != CL_SUCCESS)
    {
        printf("Error creating the iteration kernel: %d\n", result);
        close_gpu(gpu);
        return 7;
    }

    gpu->color_kernel = clCreateKernel(
        gpu->color_program, "color", &result
    );
    if (result != CL_SUCCESS)
    {
        printf("Error creating the iteration kernel: %d\n", result);
        close_gpu(gpu);
        return 7;
    }

    return 0;
}



/**
 * Uses the GPU to compute an array of pixel iteration counts
 * @param arr Array of unsigned longs to be filled with iteration counts (size width*height)
 * @param m A Mandelbrot struct
 * @param gpu A pointer to a GPU struct that holds the GPU resources
 * @param count The number of pixels in the image
 * @return 0 if successful, >0 if an error was encountered.
 * In the event of an error, a message will be printed
 */
int compute_iterations(unsigned long *arr, const Mandelbrot m, const GPU *gpu, const size_t count)
{

    clSetKernelArg(gpu->iteration_kernel, 0, sizeof(cl_mem), &gpu->iteration_buffer);
    clSetKernelArg(gpu->iteration_kernel, 1, sizeof(unsigned int), &m.image_width);
    clSetKernelArg(gpu->iteration_kernel, 2, sizeof(unsigned int), &m.image_height);
    clSetKernelArg(gpu->iteration_kernel, 3, sizeof(float), &m.z0_real);
    clSetKernelArg(gpu->iteration_kernel, 4, sizeof(float), &m.z0_imag);
    clSetKernelArg(gpu->iteration_kernel, 5, sizeof(unsigned long), &m.max_iterations);
    clSetKernelArg(gpu->iteration_kernel, 6, sizeof(float), &m.center_real);
    clSetKernelArg(gpu->iteration_kernel, 7, sizeof(float), &m.center_imag);
    clSetKernelArg(gpu->iteration_kernel, 8, sizeof(float), &m.plane_width);
    clSetKernelArg(gpu->iteration_kernel, 9, sizeof(float), &m.plane_height);

    const cl_int result = clEnqueueNDRangeKernel(gpu->queue, gpu->iteration_kernel, 1, NULL, &count, NULL, 0, NULL, NULL);
    if (result != CL_SUCCESS) {
        printf("Error enqueuing the iteration kernel: %d\n", result);
        close_gpu(gpu);
        return 1;
    }
    clFinish(gpu->queue);

    clEnqueueReadBuffer(
        gpu->queue, gpu->iteration_buffer, CL_TRUE, 0, count*sizeof(unsigned long),
        arr, 0, NULL, NULL
    );

    return 0;
}


int color_pixels(const unsigned long* iter_arr, sfUint8* pixel_arr, const Mandelbrot m, const GPU* gpu, const size_t count)
{

    clEnqueueWriteBuffer(
        gpu->queue, gpu->iteration_buffer, CL_TRUE, 0, count*sizeof(unsigned long),
        iter_arr, 0, NULL, NULL
    );

    clSetKernelArg(gpu->color_kernel, 0, sizeof(cl_mem), &gpu->iteration_buffer);
    clSetKernelArg(gpu->color_kernel, 1, sizeof(cl_mem), &gpu->pixel_buffer);
    clSetKernelArg(gpu->color_kernel, 2, sizeof(m.max_iterations), &m.max_iterations);
    clSetKernelArg(gpu->color_kernel, 3, sizeof(m.coloring_scheme), &m.coloring_scheme);

    const cl_int result = clEnqueueNDRangeKernel(gpu->queue, gpu->color_kernel, 1, NULL, &count, NULL, 0, NULL, NULL);
    if (result != CL_SUCCESS) {
        printf("Error enqueuing kernel: %d\n", result);
        close_gpu(gpu);
        return 1;
    }
    clFinish(gpu->queue);

    clEnqueueReadBuffer(
        gpu->queue, gpu->pixel_buffer, CL_TRUE, 0, 4*count*sizeof(unsigned char),
        pixel_arr, 0, NULL, NULL
    );

    return 0;
}


int main(void)
{
    // Defining the displayed Mandelbrot

    /*
    .center_real = -0.20377597154106466f,
    .center_imag =  0.6742027991613969f*/

    Mandelbrot m = {
        .image_width = 1200,
        .image_height = 900,
        .max_iterations = 100L,
        .z0_real = 0.0f,
        .z0_imag = 0.0f,
        .center_real = .0f,
        .center_imag = .0f,
        .plane_width = 4.0f,
        .plane_height = 3.0f,
        .coloring_scheme = 1,
    };

    // Used in computing image and buffer sizes
    const size_t count = m.image_width * m.image_height;

    // GPU setup
    GPU gpu = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};
    if (initialize_gpu(&gpu, count) != 0)
    {
        return -1;
    }

    // Image and iteration storage
    unsigned long* iter_array = malloc(count*sizeof(unsigned long));
    if (!iter_array)
    {
        printf("Iteration array memory allocation failed.\n");
        return -1;
    }
    unsigned char* pixel_array = malloc(4*count*sizeof(unsigned char));
    if (!pixel_array)
    {
        printf("Pixel array memory allocation failed.\n");
        free(iter_array);
        return -1;
    }
    sfTexture* texture = sfTexture_create(m.image_width, m.image_height);
    sfSprite* sprite = sfSprite_create();

    // Mouse
    int mouse_down = 0;
    sfVector2i past_position = {0,0};

    // Window
    const sfVideoMode mode = {m.image_width, m.image_height, 32};
    sfRenderWindow* window = sfRenderWindow_create(mode, "I made an interactive browser!", sfResize | sfClose, NULL);

    int recompute = 1;
    int recolor = 1;

    while (sfRenderWindow_isOpen(window))
    {

        sfEvent event;
        while (sfRenderWindow_pollEvent(window, &event))
        {
            // Quitting
            if (event.type == sfEvtClosed || sfKeyboard_isKeyPressed(sfKeyEscape))
                sfRenderWindow_close(window);

            // Click and release
            if (event.type == sfEvtMouseButtonPressed)
            {
                past_position.x = event.mouseButton.x;
                past_position.y = event.mouseButton.y;
                mouse_down = 1;
            }
            if (event.type == sfEvtMouseButtonReleased)
            {
                mouse_down = 0;
            }

            // Panning (movement while clicked)
            if (mouse_down == 1 && event.type == sfEvtMouseMoved)
            {
                const int dx = event.mouseMove.x - past_position.x;
                const int dy = event.mouseMove.y - past_position.y;
                past_position.x = event.mouseMove.x;
                past_position.y = event.mouseMove.y;

                m.center_real -= (float)dx * m.plane_width / (float)m.image_width;
                m.center_imag += (float)dy * m.plane_height / (float)m.image_height;

                recompute = 1;
            }

            // Zooming
            if (event.type == sfEvtMouseWheelScrolled)
            {
                // Get position of mouse on screen
                sfVector2i pos = sfMouse_getPositionRenderWindow(window);
                past_position.x = pos.x;
                past_position.y = pos.y;

                // Convert to location in complex plane
                float mouse_real = m.center_real - m.plane_width/2.0f + (float)past_position.x * m.plane_width / (float)m.image_width;
                float mouse_imag = m.center_imag + m.plane_height/2.0f - (float)past_position.y * m.plane_height / (float)m.image_height;

                float factor = expf(-event.mouseWheelScroll.delta/2.0f);

                // Zoom in on mouse location
                m.plane_width *= factor;
                m.plane_height *= factor;

                m.center_real -= (mouse_real - m.center_real)*(factor - 1);
                m.center_imag -= (mouse_imag - m.center_imag)*(factor - 1);

                recompute = 1;
            }

            //Check boundaries
            if (m.plane_width > 8)
            {
                m.plane_width = 8.0f;
                m.plane_height = 6.0f;
            }
            if (m.center_real > 2.0f)
                m.center_real = 2.0f;
            if (m.center_real < -2.0f)
                m.center_real = -2.0f;
            if (m.center_imag > 1.5f)
                m.center_imag = 1.5f;
            if (m.center_imag < -1.5f)
                m.center_imag = -1.5f;

            // Iterations
            if (sfKeyboard_isKeyPressed(sfKeyUp))
            {
                m.max_iterations += m.max_iterations / 2;
                recompute = 1;
            }

            if (sfKeyboard_isKeyPressed(sfKeyDown))
            {
                m.max_iterations -= m.max_iterations / 3;
                recompute = 1;
            }

            // Coloring
            if (sfKeyboard_isKeyPressed(sfKeyNum1))
            {
                m.coloring_scheme = 1;
                recolor = 1;
            }
            if (sfKeyboard_isKeyPressed(sfKeyNum2))
            {
                m.coloring_scheme = 2;
                recolor = 1;
            }
            if (sfKeyboard_isKeyPressed(sfKeyNum3))
            {
                m.coloring_scheme = 3;
                recolor = 1;
            }
            if (sfKeyboard_isKeyPressed(sfKeyNum4))
            {
                m.coloring_scheme = 4;
                recolor = 1;
            }
            if (sfKeyboard_isKeyPressed(sfKeyNum5))
            {
                m.coloring_scheme = 5;
                recolor = 1;
            }
            if (sfKeyboard_isKeyPressed(sfKeyNum6))
            {
                m.coloring_scheme = 6;
                recolor = 1;
            }
            if (sfKeyboard_isKeyPressed(sfKeyNum7))
            {
                m.coloring_scheme = 7;
                recolor = 1;
            }
        }

        if (recompute == 1)
        {
            // Mandelbrot image
            int computed_successfully = compute_iterations(iter_array, m, &gpu, count);
            if (computed_successfully != 0)
            {
                sfSprite_destroy(sprite);
                sfTexture_destroy(texture);
                sfRenderWindow_destroy(window);
                free(iter_array);
                free(pixel_array);

                close_gpu(&gpu);

                return computed_successfully;
            }


            int colored_successfully = color_pixels(iter_array, pixel_array, m, &gpu, count);
            if (colored_successfully != 0)
            {
                sfSprite_destroy(sprite);
                sfTexture_destroy(texture);
                sfRenderWindow_destroy(window);
                free(iter_array);
                free(pixel_array);

                close_gpu(&gpu);

                return colored_successfully;
            }

            sfTexture_updateFromPixels(texture, pixel_array, m.image_width, m.image_height, 0, 0);
            sfSprite_setTexture(sprite, texture, sfTrue);

            recompute = 0;
            recolor = 0;
        }
        if (recolor == 1)
        {
            int colored_successfully = color_pixels(iter_array, pixel_array, m, &gpu, count);
            if (colored_successfully != 0)
            {
                sfSprite_destroy(sprite);
                sfTexture_destroy(texture);
                sfRenderWindow_destroy(window);
                free(iter_array);
                free(pixel_array);

                close_gpu(&gpu);

                return colored_successfully;
            }


            sfTexture_updateFromPixels(texture, pixel_array, m.image_width, m.image_height, 0, 0);
            sfSprite_setTexture(sprite, texture, sfTrue);

            recolor = 0;
        }

        sfRenderWindow_clear(window, sfBlack);
        sfRenderWindow_drawSprite(window, sprite, NULL);
        sfRenderWindow_display(window);
    }

    // Clean up
    sfSprite_destroy(sprite);
    sfTexture_destroy(texture);
    sfRenderWindow_destroy(window);
    free(iter_array);
    free(pixel_array);

    close_gpu(&gpu);

    return 0;
}