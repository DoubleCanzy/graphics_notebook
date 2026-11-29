#include <eigen3/Eigen/Eigen>
#include <iostream>
#include <opencv2/opencv.hpp>

#include "Triangle.hpp"
#include "rasterizer.hpp"

constexpr double MY_PI = 3.1415926;

Eigen::Matrix4f get_rotation(Eigen::Vector3f axis, float angle)
{
    Eigen::Matrix4f rotation = Eigen::Matrix4f::Identity();

    // 零向量没有方向，这里约定返回单位矩阵。
    if (axis.squaredNorm() == 0.0f) {
        return rotation;
    }

    const Eigen::Vector3f u = axis.normalized();
    const float radians = angle * MY_PI / 180.0;
    const float c = std::cos(radians);
    const float s = std::sin(radians);

    Eigen::Matrix3f cross;
    cross << 0.0f,  -u.z(),  u.y(),
             u.z(),  0.0f,  -u.x(),
            -u.y(),  u.x(),  0.0f;

    rotation.block<3, 3>(0, 0) =
        c * Eigen::Matrix3f::Identity()
        + (1.0f - c) * (u * u.transpose())
        + s * cross;

    return rotation;
}

//和这个矩阵相乘，得到以相机为原点，描述三角形的三个顶点在哪儿。
Eigen::Matrix4f get_view_matrix(Eigen::Vector3f eye_pos) {
    Eigen::Matrix4f view = Eigen::Matrix4f::Identity();

    Eigen::Matrix4f translate;
    translate << 1, 0, 0, -eye_pos[0], 0, 1, 0, -eye_pos[1], 0, 0, 1, -eye_pos[2], 0, 0, 0, 1;

    view = translate * view;

    return view;
}

//在三维场景里转动三角形。
Eigen::Matrix4f get_model_matrix(float rotation_angle) {
    Eigen::Matrix4f model = Eigen::Matrix4f::Identity();

    // TODO: Implement this function
    // Create the model matrix for rotating the triangle around the Z axis.
    // Then return it.
    // const float radians = rotation_angle * MY_PI / 180.0;
    // const float c = std::cos(radians);
    // const float s = std::sin(radians);

    // model<<c,-s,0,0,
    //         s,c,0,0,
    //         0,0,1,0,
    //         0,0,0,1;
    model = get_rotation(Eigen::Vector3f(1.0f, 1.0f, 0.0f), rotation_angle);

    return model;
}

//projection：做透视投影。代码接着除以 w，再把 x、`y` 换算成屏幕坐标。
Eigen::Matrix4f get_projection_matrix(float eye_fov, float aspect_ratio, float zNear, float zFar) {
    // Students will implement this function
    //这是什么意思？初始化为单位矩阵？
    Eigen::Matrix4f projection = Eigen::Matrix4f::Identity();

    // TODO: Implement this function
    // Create the projection matrix for the given parameters.
    const float half_fov=eye_fov*MY_PI/360.0;
    const float half_height = zNear * std::tan(half_fov);
    const float half_width = half_height * aspect_ratio;
    const float depth_range = zFar - zNear;
    projection <<zNear / half_width, 0, 0, 0
                ,0, zNear / half_height,0, 0
                ,0, 0, -(zFar + zNear) / depth_range, -(2.0f * zFar * zNear) / depth_range
                ,0, 0, -1, 0;
    // Then return it.

    return projection;
}


int main(int argc, const char** argv) {
    float angle = 0;
    bool command_line = false;
    std::string filename = "output.png";
    //这又是在干嘛？
    if (argc >= 3) {
        command_line = true;
        angle = std::stof(argv[2]);  // -r by default
        if (argc == 4) {
            filename = std::string(argv[3]);
        } else
            return 0;
    }
    // 创建光栅化器对象
    // 这个光栅化器对象是干什么的呢？
    rst::rasterizer r(700, 700);
    //相机的位置
    Eigen::Vector3f eye_pos = {0, 0, 5};
    // 需要被光栅化的三角形，这是三个顶点组成的列表
    std::vector<Eigen::Vector3f> pos{{2, 0, -2}, {0, 2, -2}, {-2, 0, -2}};
    // 3f代表三个浮点数，3i代表三个整数，这个表示三个向量的下标
    std::vector<Eigen::Vector3i> ind{{0, 1, 2}};
    // auto 让编译器根据返回值推断变量的类型。
    // 让它读取（记忆）这个三个点和对应的标号
    auto pos_id = r.load_positions(pos);
    auto ind_id = r.load_indices(ind);

    int key = 0;
    int frame_count = 0;

    if (command_line) {
        r.clear(rst::Buffers::Color | rst::Buffers::Depth);
        //给一个旋转的角度，实现旋转
        r.set_model(get_model_matrix(angle));
        //设定相机的位置
        r.set_view(get_view_matrix(eye_pos));
        //求相机的垂直视野角（可自取），画面的宽 ÷ 高，这里画面是 700 × 700，所以是 1。
        //近平面离相机 0.1 个单位。	远平面离相机 50 个单位。
        r.set_projection(get_projection_matrix(45, 1, 0.1, 50));
        // 画三角形，给你数据列表
        r.draw(pos_id, ind_id, rst::Primitive::Triangle);
        //`frame_buffer()` 取出光栅化器保存像素颜色的缓冲区，`.data()` 取得这块数据的起始地址。OpenCV 用这块像素数据来构建 image。
        //data()是给 OpenCV 的画完线之后的像素颜色数据。
        //CV_32FC3。它告诉 OpenCV 每个像素的数据怎么读。`32F` 表示每个颜色值是一个 32 位浮点数，`C3` 表示每个像素有 3 个颜色通道。
        cv::Mat image(700, 700, CV_32FC3, r.frame_buffer().data());
        //CV_8UC3 里的 C3 还是三个颜色通道。`8U` 表示每个颜色值用一个 8 位无符号整数来存。最后的 1.0f 是缩放倍数，乘以 1 就是按原来的亮度转换。
        image.convertTo(image, CV_8UC3, 1.0f);

        cv::imwrite(filename, image);

        return 0;
    }

    while (key != 27) {
        r.clear(rst::Buffers::Color | rst::Buffers::Depth);

        r.set_model(get_model_matrix(angle));
        r.set_view(get_view_matrix(eye_pos));
        //相机角度/宽高比/近平面坐标/原平面坐标
        r.set_projection(get_projection_matrix(45, 1, 0.1, 50));

        r.draw(pos_id, ind_id, rst::Primitive::Triangle);

        cv::Mat image(700, 700, CV_32FC3, r.frame_buffer().data());
        image.convertTo(image, CV_8UC3, 1.0f);

        cv::imshow("image", image);
        //这行让程序短暂等一下键盘输入。`10` 的单位是毫秒。如果这次收到了按键，函数就返回按键对应的编号，存进 key。
        key = cv::waitKey(10);

        std::cout << "frame count: " << frame_count++ << '\n';

        if (key == 'a') {
            angle += 10;
        } else if (key == 'd') {
            angle -= 10;
        }
    }

    return 0;
}
