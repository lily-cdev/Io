#include <core.h>

struct Proto_Core Core = {
    .Resolution = { 3840, 2160 },
    .Stride = 240,
    .Materials = {
        { .Name = "kclo3", .Frequency = 15, .Node_Color = { 234, 232, 225, 255 } },
        { .Name = "iron", .Frequency = 30, .Node_Color = { 175, 91, 70, 255 } },
        { .Name = "sulfur", .Frequency = 70, .Node_Color = { 197, 189, 42, 255 } },
        { .Name = "silica", .Frequency = 100, .Node_Color = { 219, 212, 191, 255 } },
        { .Name = "components" },
        { .Name = "meat" },
        { .Name = "skin" },
        { .Name = "bone" }
    }
};
struct Proto_Host Host = { };
struct Proto_Interface Interface = { };
struct Proto_Colors Colors = {
    .Pure_White = (Color){ 255, 255, 255, 255 },
    .Cherry_Pink = (Color){ 255, 183, 197, 255 },
    .Abyss_Black = (Color){ 0, 0, 0, 255 },
    .Basalt_Gray = (Color){ 76, 74, 74, 255 },
    .Solid_Gray = (Color){ 138, 140, 140, 255 },
    .Turquoise = (Color){ 32, 178, 170, 255 },
    .Blood = (Color){ 136, 8, 8, 255 }
};