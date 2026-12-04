#ifndef BMP_H
#define BMP_H

#include <def.h>
#include <cio.h>
#include "display-base.pph"

#pragma pack(push, 1)
typedef struct {
    u16 bfType;
    u32 bfSize;
    u16 bfReserved1;
    u16 bfReserved2;
    u32 bfOffBits;
} bmp_file_header_t;

typedef struct {
    u32 biSize;
    i32 biWidth;
    i32 biHeight;
    u16 biPlanes;
    u16 biBitCount;
    u32 biCompression;
    u32 biSizeImage;
    i32 biXPelsPerMeter;
    i32 biYPelsPerMeter;
    u32 biClrUsed;
    u32 biClrImportant;
} bmp_info_header_t;

#pragma pack(pop)
static bool draw_bitmap(Display *d, const u8 *data, size_t size, i32 dest_x, i32 dest_y)
{
    if (d == nullptr || data == nullptr || size < sizeof(bmp_file_header_t) + sizeof(bmp_info_header_t))
        return false;
        
    const bmp_file_header_t *file_hdr = (const bmp_file_header_t *)data;
    const bmp_info_header_t *info_hdr = (const bmp_info_header_t *)(data + sizeof(bmp_file_header_t));

    if (file_hdr->bfType != 0x4D42)
    {
        printf("draw_bitmap: Invalid BMP signature\n");
        return false;
    }

    if (info_hdr->biSize < sizeof(bmp_info_header_t))
    {
        printf("draw_bitmap: Unsupported BMP header size\n");
        return false;
    }

    if (info_hdr->biCompression != 0)
    {
        printf("draw_bitmap: Compressed BMPs not supported\n");
        return false;
    }

    if (info_hdr->biBitCount != 24 && info_hdr->biBitCount != 32)
    {
        printf("draw_bitmap: Only 24-bit and 32-bit BMPs supported\n");
        return false;
    }

    if (info_hdr->biWidth <= 0 || info_hdr->biHeight == 0)
        return false;

    u32 bpp = info_hdr->biBitCount / 8;
    i32 width = info_hdr->biWidth;
    i64 raw_height = info_hdr->biHeight;

    bool bottom_up = raw_height > 0;
    i64 height64 = bottom_up ? raw_height : -raw_height;
    if (height64 > INT32_MAX)
        return false;
    i32 height = (i32)height64;
    u64 row_stride = ((u64)(u32)width * bpp + 3ull) & ~3ull;
    u64 pixel_bytes = (u64)(u32)height * row_stride;
    if (file_hdr->bfOffBits > size || pixel_bytes > (u64)size - file_hdr->bfOffBits)
        return false;

    i64 sy0 = dest_y < 0 ? 0 : (i64)dest_y;
    i64 sy1 = (i64)dest_y + height;
    if (sy1 > (i64)d->height) sy1 = (i64)d->height;
    if (sy0 >= sy1) return true;

    i64 sx0 = dest_x < 0 ? 0 : (i64)dest_x;
    i64 sx1 = (i64)dest_x + width;
    if (sx1 > (i64)d->width) sx1 = (i64)d->width;
    if (sx0 >= sx1) return true;

    i32 y_start = (i32)(sy0 - dest_y);
    i32 y_end   = (i32)(sy1 - dest_y);
    i32 x_start = (i32)(sx0 - dest_x);
    i32 x_end   = (i32)(sx1 - dest_x);

    const u8 *pixels = data + file_hdr->bfOffBits;
    for (i32 y = y_start; y < y_end; y++)
    {
        i32 screen_y = dest_y + y;
        i32 src_row = bottom_up ? (height - 1 - y) : y;
        const u8 *row_ptr = pixels + (size_t)src_row * (size_t)row_stride;

        i32 x = x_start;
        while (x < x_end)
        {
            const u8 *px = row_ptr + (size_t)x * bpp;
            u8 b = px[0];
            u8 g = px[1];
            u8 r = px[2];
            u32 c = CALL(d, color, r, g, b);

            i32 run = 1;
            while (x + run < x_end)
            {
                const u8 *npx = row_ptr + (size_t)(x + run) * bpp;
                if (npx[0] != b || npx[1] != g || npx[2] != r)
                    break;
                run++;
            }

            if (run == 1)
                CALL(d, put, dest_x + x, screen_y, c);
            else
                CALL(d, fill_rect, dest_x + x, screen_y, run, 1, c);

            x += run;
        }
    }

    return true;
}

#endif