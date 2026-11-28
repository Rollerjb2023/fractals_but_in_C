//
// Created by Brandon K Roller on 10/18/25.
//

#ifndef COLORING_UTILS_H
#define COLORING_UTILS_H

void log_gray
(
    const unsigned long iterations,
    const unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
);

void red_green_blue
(
    const unsigned long iterations,
    const unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
);

void metallic_continuous(unsigned long iterations, unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
);

void frostbite(unsigned long iterations, unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
);

void rainbow(unsigned long iterations, unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
);

void sine_coloring(unsigned long iterations, unsigned long max_iterations,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
);

void distance_test(double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
    );

void tanh_coloring(double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
    );

void snowflake(double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
);

void metallic_distance(unsigned long iterations, unsigned long max_iterations, double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
);

void red_green_blue_distance(unsigned long iterations, unsigned long max_iterations, double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
);

void frostbite_white_background(unsigned long iterations, unsigned long max_iterations, double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
);

void rainbow_glow(unsigned long iterations, unsigned long max_iterations, double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
);

void sine_distance(unsigned long iterations, unsigned long max_iterations, double distance, double scale,
    unsigned char *red,
    unsigned char *green,
    unsigned char *blue,
    unsigned char *alpha
);

#endif //COLORING_UTILS_H
