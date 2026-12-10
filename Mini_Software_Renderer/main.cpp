#include <cmath>
#include <tuple>
#include <algorithm>
#include "geometry.h"
#include "model.h"
#include "tgaimage.h"

constexpr int width  = 800;
constexpr int height = 800;
//constexpr用在变量声明里，表示这个变量必须用编译时就能求值的表达式初始化，而且初始化后不能修改。
////编译时就能求值的表达式是什么意思？详细解释一下这里包含的知识？
constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
constexpr TGAColor green   = {  0, 255,   0, 255};
constexpr TGAColor red     = {  0,   0, 255, 255};
constexpr TGAColor blue    = {255, 128,  64, 255};
constexpr TGAColor yellow  = {  0, 200, 255, 255};

void line_1(int ax,int ay,int bx,int by,TGAImage &framebuffer, TGAColor color){
    //t 表示沿着线段走了多远。从 0 开始，每次增加约 0.02，也就是每次往前走整条线段的 2%。
    for(float t=0.;t<1;t+=.02){
        //把位移乘以 t，再加到起点坐标上，就得到线段上的一个位置。这叫线性插值。
        //像素坐标必须是整数，所以 std::round 把它们舍入到最近的整数
        int x=std::round(ax+(bx-ax)*t);
        int y=std::round(ay+(by-ay)*t);
        //接着 framebuffer.set(x, y, color) 给这个像素上色
        framebuffer.set(x,y,color);
    }
}


void line_2(int ax,int ay,int bx,int by,TGAImage &framebuffer, TGAColor color){
    for (int x=ax; x<=bx; x++) {
        float t = (x-ax) / static_cast<float>(bx-ax);
        int y = std::round( ay + (by-ay)*t );
        framebuffer.set(x, y, color);
    }
}


void line_3(int ax,int ay,int bx,int by,TGAImage &framebuffer, TGAColor color){
    if (ax>bx) { // make it left−to−right
            std::swap(ax, bx);
            std::swap(ay, by);
        }
    for (int x=ax; x<=bx; x++) {
        float t = (x-ax) / static_cast<float>(bx-ax);
        int y = std::round( ay + (by-ay)*t );
        framebuffer.set(x, y, color);
    }
}

void line(int ax, int ay, int bx, int by, TGAImage &framebuffer, TGAColor color) {
    bool steep = std::abs(ax-bx) < std::abs(ay-by);
    if (steep) { // if the line is steep, we transpose the image
        std::swap(ax, ay);
        std::swap(bx, by);
    }
    if (ax>bx) { // make it left−to−right
        std::swap(ax, bx);
        std::swap(ay, by);
    }
    for (int x=ax; x<=bx; x++) {
        float t = (x-ax) / static_cast<float>(bx-ax);
        int y = std::round( ay + (by-ay)*t );
        //这里的x，y代表的是被上色的点的x和y坐标。因为我们可能把图像转置了，所以原本的通过x求t再求y，变成了求y再求t得到x。这里的x应该是y而y应该是x，才能正确地给像素上色。
        if (steep) // if transposed, de−transpose
            framebuffer.set(y, x, color);
        else
            framebuffer.set(x, y, color);
    }
}

// void line(int ax, int ay, int bx, int by, TGAImage &framebuffer, TGAColor color) {
//     bool steep = std::abs(ax-bx) < std::abs(ay-by);
//     if (steep) { // if the line is steep, we transpose the image
//         std::swap(ax, ay);
//         std::swap(bx, by);
//     }
//     if (ax>bx) { // make it left−to−right
//         std::swap(ax, bx);
//         std::swap(ay, by);
//     }
//     int y = ay;
//     int ierror = 0;
//     for (int x=ax; x<=bx; x++) {
//         if (steep) // if transposed, de−transpose
//             framebuffer.set(y, x, color);
//         else
//             framebuffer.set(x, y, color);
//         ierror += 2 * std::abs(by-ay);
//         if (ierror > bx - ax) {
//             y += by > ay ? 1 : -1;
//             ierror -= 2 * (bx-ax);
//         }
//     }
// }

double triangle_area(int ax, int ay, int bx, int by, int cx, int cy) {
    return ((ay-by)*(cx-bx)-(ax-bx)*(cy-by));
}


void triangle(int ax, int ay,TGAColor colora, int bx, int by,TGAColor colorb, int cx, int cy,TGAColor colorc, TGAImage &framebuffer) {
    double all_area = triangle_area(ax, ay, bx, by, cx, cy);
    // line(ax, ay, bx, by, framebuffer, color);
    // line(bx, by, cx, cy, framebuffer, color);
    // line(cx, cy, ax, ay, framebuffer, color);
    for (int y = std::min({ay, by, cy}); y <= std::max({ay, by, cy}); y++) {
        for (int x = std::min({ax, bx, cx}); x <= std::max({ax, bx, cx}); x++) {
            float x_sample = x + 0.5f;
            float y_sample = y + 0.5f;
            double alpha = triangle_area(x_sample, y_sample, bx, by, cx, cy)/all_area;
            double beta  = triangle_area(ax, ay, x_sample, y_sample, cx, cy)/all_area;
            double gamma = triangle_area(ax, ay, bx, by, x_sample, y_sample)/all_area;
            if (alpha >= 0 && beta >= 0 && gamma >= 0) {
                TGAColor color;
                for (int i = 0; i < 4; i++) {
                    color.bgra[i] = static_cast<unsigned char>(alpha * colora.bgra[i] + beta * colorb.bgra[i] + gamma * colorc.bgra[i]);
                }
                framebuffer.set(x, y, color);
            }
        }
}
}
//bgra[4] = {0,0,0,0};
int main(int argc, char** argv) {
    TGAImage framebuffer(width, height, TGAImage::RGB);
    triangle(  7, 45,red,   35, 100, white,   45,  60, green, framebuffer);
    triangle(120, 35,red,   90, 5, white,     45, 110, green, framebuffer);
    triangle(115, 83, red,   80, 90, white,    85, 120, green, framebuffer);

    framebuffer.write_tga_file("framebuffer.tga");
    return 0;
}




// int main(int argc, char** argv) {
//     constexpr int width  = 64;
//     constexpr int height = 64;
//     //创建一张 64 × 64 的图像。每个像素占 3 字节，构造函数把像素数据初始化为 0，所以画布一开始是黑色的。
//     TGAImage framebuffer(width, height, TGAImage::RGB);
//     int ax =  7, ay =  3;
//     int bx = 12, by = 37;
//     int cx = 62, cy = 53;
//     //把 (7, 3)、(12, 37) 和 (62, 53) 设为白色。每次调用只修改一个像素。
//     framebuffer.set(ax, ay, white);
//     framebuffer.set(bx, by, white);
//     framebuffer.set(cx, cy, white);
//     line(ax, ay, bx, by, framebuffer, blue);
//     line(cx, cy, bx, by, framebuffer, green);
//     line(cx, cy, ax, ay, framebuffer, yellow);
//     line(ax, ay, cx, cy, framebuffer, red);
//     //把图像保存到程序的当前工作目录。
//     framebuffer.write_tga_file("framebuffer.tga");
//     return 0;
// }

// std::tuple<int,int> project(vec3 v) { // First of all, (x,y) is an orthogonal projection of the vector (x,y,z).
//     return { (v.x + 1.) *  width/2,   // Second, since the input models are scaled to have fit in the [-1,1]^3 world coordinates,
//              (v.y + 1.) * height/2 }; // we want to shift the vector (x,y) and then scale it to span the entire screen.
// }

// int main(int argc, char** argv) {
//     if (argc != 2) {
//         std::cerr << "Usage: " << argv[0] << " obj/model.obj" << std::endl;
//         return 1;
//     }

//     Model model(argv[1]);
//     TGAImage framebuffer(width, height, TGAImage::RGB);

//     for (int i=0; i<model.nfaces(); i++) { // iterate through all triangles
//         auto [ax, ay] = project(model.vert(i, 0).xyz());
//         auto [bx, by] = project(model.vert(i, 1).xyz());
//         auto [cx, cy] = project(model.vert(i, 2).xyz());
//         line(ax, ay, bx, by, framebuffer, red);
//         line(bx, by, cx, cy, framebuffer, red);
//         line(cx, cy, ax, ay, framebuffer, red);
//     }

//     for (int i=0; i<model.nverts(); i++) { // iterate through all vertices
//         vec3 v = model.vert(i).xyz();            // get i-th vertex
//         auto [x, y] = project(v);          // project it to the screen
//         framebuffer.set(x, y, white);
//     }

//     framebuffer.write_tga_file("framebuffer.tga");
//     return 0;
// }


