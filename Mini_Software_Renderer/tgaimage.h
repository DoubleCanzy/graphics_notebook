////#pragma once
#pragma once
#include <cstdint>
#include <fstream>
#include <vector>

////#pragma pack(push,1)
#pragma pack(push,1)

struct TGAHeader {
    std::uint8_t  idlength = 0;
    std::uint8_t  colormaptype = 0;
    std::uint8_t  datatypecode = 0;
    std::uint16_t colormaporigin = 0;
    std::uint16_t colormaplength = 0;
    std::uint8_t  colormapdepth = 0;
    std::uint16_t x_origin = 0;
    std::uint16_t y_origin = 0;
    std::uint16_t width = 0;
    std::uint16_t height = 0;
    std::uint8_t  bitsperpixel = 0;
    std::uint8_t  imagedescriptor = 0;
};
#pragma pack(pop)

struct TGAColor {
	//4 个元素的数组。每个元素占 1 字节
    std::uint8_t bgra[4] = {0,0,0,0};
    std::uint8_t bytespp = 4;
	//重载下标运算符。写 color[2] 时，C++ 会调用 color.operator[](2)，访问 bgra[2]，也就是红色通道。
    std::uint8_t& operator[](const int i) { return bgra[i]; }
};

//TGAImage 表示一整张图片
struct TGAImage {
	//enum 给几个整数起了名字。这里的整数正好表示每个像素占多少字节。灰度图占 1 字节，RGB 占 3 字节，RGBA 占 4 字节。
    enum Format { GRAYSCALE=1, RGB=3, RGBA=4 };
    //构造函数
    TGAImage() = default;
    TGAImage(const int w, const int h, const int bpp);

    //从 TGA 文件读取图像，返回 bool 表示是否成功
    bool read_tga_file(const std::string filename);
    //保存成 TGA 文件。`vflip` 控制文件头记录的垂直方向，`rle` 控制是否使用游程编码压缩。两个参数默认都是 true，所以可以只传文件名。
    bool write_tga_file(const std::string filename, const bool vflip=true, const bool rle=true) const;
    //把内存中的像素左右翻转或上下翻转。
    void flip_horizontally();
    void flip_vertically();
    //读取或设置坐标 (x, y) 处的像素。
    TGAColor get(const int x, const int y) const;
    void set(const int x, const int y, const TGAColor &c);
    //返回图像宽度和高度。
    int width()  const;
    int height() const;
private:
    bool   load_rle_data(std::ifstream &in);
    bool unload_rle_data(std::ofstream &out) const;
    int w = 0, h = 0;
    std::uint8_t bpp = 0;
    //带参数的构造函数会用 data(w * h * bpp, 0) 来初始化这个成员。
    //一个 vector 元素就是一个字节。 对这张 RGB 图来说，一个像素占连续三个元素，按 B、G、R 顺序存放。比如 data[0]、`data[1]`、`data[2]` 就是第一个像素的三个颜色通道。
    std::vector<std::uint8_t> data = {};
};
