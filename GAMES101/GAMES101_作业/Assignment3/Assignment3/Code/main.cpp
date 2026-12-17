#include <iostream>
#include <opencv2/opencv.hpp>
#include <algorithm>
#include <cmath>

#include "global.hpp"
#include "rasterizer.hpp"
#include "Triangle.hpp"
#include "Shader.hpp"
#include "Texture.hpp"
#include "OBJ_Loader.h"

Eigen::Matrix4f get_view_matrix(Eigen::Vector3f eye_pos)
{
    Eigen::Matrix4f view = Eigen::Matrix4f::Identity();

    Eigen::Matrix4f translate;
    translate << 1,0,0,-eye_pos[0],
                 0,1,0,-eye_pos[1],
                 0,0,1,-eye_pos[2],
                 0,0,0,1;

    view = translate*view;

    return view;
}

Eigen::Matrix4f get_model_matrix(float angle)
{
    Eigen::Matrix4f rotation;
    angle = angle * MY_PI / 180.f;
    rotation << cos(angle), 0, sin(angle), 0,
                0, 1, 0, 0,
                -sin(angle), 0, cos(angle), 0,
                0, 0, 0, 1;

    Eigen::Matrix4f scale;
    scale << 2.5, 0, 0, 0,
              0, 2.5, 0, 0,
              0, 0, 2.5, 0,
              0, 0, 0, 1;

    Eigen::Matrix4f translate;
    translate << 1, 0, 0, 0,
            0, 1, 0, 0,
            0, 0, 1, 0,
            0, 0, 0, 1;

    return translate * rotation * scale;
}

Eigen::Matrix4f get_projection_matrix(float eye_fov, float aspect_ratio, float zNear, float zFar)
{
    Eigen::Matrix4f projection = Eigen::Matrix4f::Identity();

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

Eigen::Vector3f vertex_shader(const vertex_shader_payload& payload)
{
    return payload.position;
}

Eigen::Vector3f normal_fragment_shader(const fragment_shader_payload& payload)
{
    Eigen::Vector3f return_color = (payload.normal.head<3>().normalized() + Eigen::Vector3f(1.0f, 1.0f, 1.0f)) / 2.f;
    Eigen::Vector3f result;
    result << return_color.x() * 255, return_color.y() * 255, return_color.z() * 255;
    return result;
}

static Eigen::Vector3f reflect(const Eigen::Vector3f& vec, const Eigen::Vector3f& axis)
{
    auto costheta = vec.dot(axis);
    return (2 * costheta * axis - vec).normalized();
}

struct light
{
    Eigen::Vector3f position;
    Eigen::Vector3f intensity;
};

Eigen::Vector3f texture_fragment_shader(const fragment_shader_payload& payload)
{
    Eigen::Vector3f return_color = {0, 0, 0};
    //如果有纹理，就根据这个片元对应的纹理坐标转化为uv坐标去获取纹理颜色
    if (payload.texture)
    {
        float u = payload.tex_coords.x();
        float v = payload.tex_coords.y();

        return_color = payload.texture->getColor(u, v);
    }
    Eigen::Vector3f texture_color;
    texture_color << return_color.x(), return_color.y(), return_color.z();

    Eigen::Vector3f ka = Eigen::Vector3f(0.005, 0.005, 0.005);
    Eigen::Vector3f kd = texture_color / 255.f;//这里变成了0-1之间的值，材质反射漫反射光的能力
    Eigen::Vector3f ks = Eigen::Vector3f(0.7937, 0.7937, 0.7937);

    auto l1 = light{{20, 20, 20}, {500, 500, 500}};
    auto l2 = light{{-20, 20, 0}, {500, 500, 500}};

    std::vector<light> lights = {l1, l2};
    Eigen::Vector3f amb_light_intensity{10, 10, 10};
    Eigen::Vector3f eye_pos{0, 0, 10};

    float p = 150;

    Eigen::Vector3f color = texture_color;
    Eigen::Vector3f point = payload.view_pos;
    Eigen::Vector3f normal = payload.normal;

    Eigen::Vector3f result_color = {0, 0, 0};
    for (auto& light : lights)
    {
        // TODO: For each light source in the code, calculate what the *ambient*, *diffuse*, and *specular* 
        // components are. Then, accumulate that result on the *result_color* object.
        //环境光
        Eigen::Vector3f ambient = ka.cwiseProduct(amb_light_intensity);
        //漫反射
        Eigen::Vector3f light_vec = light.position - point;
        Eigen::Vector3f L = light_vec.normalized();
        Eigen::Vector3f N = normal.normalized();
        float cos_theta = std::max(0.0f, N.dot(L));
        float r2 = light_vec.squaredNorm();
        Eigen::Vector3f intensity = light.intensity / r2;
        Eigen::Vector3f diffuse =kd.cwiseProduct(intensity) * cos_theta;
        //高光
        Eigen::Vector3f V =(eye_pos - point).normalized();
        Eigen::Vector3f H =(L + V).normalized();
        float spec_factor = std::pow(std::max(0.0f, N.dot(H)), p);
        Eigen::Vector3f specular = ks.cwiseProduct(intensity) * spec_factor;
        result_color += ambient + diffuse + specular;
    }

    return result_color * 255.f;
}

Eigen::Vector3f phong_fragment_shader(const fragment_shader_payload& payload)
{
    Eigen::Vector3f ka = Eigen::Vector3f(0.005, 0.005, 0.005);
    Eigen::Vector3f kd = payload.color;//材质反射漫反射光的能力
    Eigen::Vector3f ks = Eigen::Vector3f(0.7937, 0.7937, 0.7937);

    auto l1 = light{{20, 20, 20}, {500, 500, 500}};//灯，位置和强度
    auto l2 = light{{-20, 20, 0}, {500, 500, 500}};

    std::vector<light> lights = {l1, l2};
    Eigen::Vector3f amb_light_intensity{10, 10, 10};//环境光强度
    Eigen::Vector3f eye_pos{0, 0, 10};//框架提供的观察者位置

    float p = 150;

    Eigen::Vector3f color = payload.color;
    Eigen::Vector3f point = payload.view_pos;//是当前正在着色的点
    Eigen::Vector3f normal = payload.normal;//是这个点的法线

    Eigen::Vector3f result_color = {0, 0, 0};
    for (auto& light : lights)
    {
        // TODO: For each light source in the code, calculate what the *ambient*, *diffuse*, and *specular* 
        // components are. Then, accumulate that result on the *result_color* object.
        //环境光
        Eigen::Vector3f ambient = ka.cwiseProduct(amb_light_intensity);
        //漫反射
        Eigen::Vector3f light_vec = light.position - point;
        Eigen::Vector3f L = light_vec.normalized();
        Eigen::Vector3f N = normal.normalized();
        float cos_theta = std::max(0.0f, N.dot(L));
        float r2 = light_vec.squaredNorm();
        Eigen::Vector3f intensity = light.intensity / r2;
        Eigen::Vector3f diffuse =kd.cwiseProduct(intensity) * cos_theta;
        //高光
        Eigen::Vector3f V =(eye_pos - point).normalized();
        Eigen::Vector3f H =(L + V).normalized();
        float spec_factor = std::pow(std::max(0.0f, N.dot(H)), p);
        Eigen::Vector3f specular = ks.cwiseProduct(intensity) * spec_factor;
        result_color += ambient + diffuse + specular;
    }

    return result_color * 255.f;
}



// 任务 5、6 共用高度图计算。传入片元副本，保留原始插值数据。
static fragment_shader_payload perturb_surface(fragment_shader_payload pixel, bool displace)
{
    const auto tex = pixel.texture;
    if (!tex) return pixel;

    constexpr float kh = 0.2f, kn = 0.1f;
    const Eigen::Vector3f n = pixel.normal.normalized();

    // 把参考轴投影到切平面得到切线。法线接近 Y 轴时改用 X 轴，避免零向量。
    Eigen::Vector3f axis(0, 1, 0);
    if (std::abs(n.y()) > 0.9999f)
    {
        axis = Eigen::Vector3f(1, 0, 0);
    }
    const Eigen::Vector3f t = (axis - axis.dot(n) * n).normalized();
    const Eigen::Vector3f b = n.cross(t);
    Eigen::Matrix3f TBN;
    TBN.col(0) = t;
    TBN.col(1) = b;
    TBN.col(2) = n;

    const float u = pixel.tex_coords.x();
    const float v = pixel.tex_coords.y();
    const int w = tex->width;
    const int h = tex->height;

    // 用 RGB 向量长度表示高度。getColor 会翻转 V，边界采样限制在最外层纹素中心。
    const auto height = [tex, w, h](float x, float y) {
        x = std::clamp(x, 0.5f / w, 1.f - 0.5f / w);
        y = std::clamp(y, 0.5f / h, 1.f - 0.5f / h);
        return tex->getColor(x, y).norm();
    };

    // 分别沿 U、V 前进一个纹素，用高度差估计表面坡度。
    const float h0 = height(u, v);
    const float dU = kh * kn * (height(u + 1.f / w, v) - h0);
    const float dV = kh * kn * (height(u, v + 1.f / h) - h0);

    // 仅任务 6 沿原始法线移动着色点。此时光栅化已完成，模型轮廓不变。
    if (displace)
    {
        pixel.view_pos += kn * h0 * n;
    }

    // 局部法线垂直于两个坡面切向量 (1,0,dU) 和 (0,1,dV)。
    // 用 TBN 把它转换回观察空间，再归一化。
    const Eigen::Vector3f local_normal(-dU, -dV, 1.f);
    pixel.normal = (TBN * local_normal).normalized();
    return pixel;
}

Eigen::Vector3f displacement_fragment_shader(const fragment_shader_payload& payload)
{
    // 任务 6 同时修改位置和法线，复用任务 3 的光照计算。
    const auto pixel = perturb_surface(payload, true);
    return phong_fragment_shader(pixel);
}

Eigen::Vector3f bump_fragment_shader(const fragment_shader_payload& payload)
{
    // 任务 5 只扰动法线，按作业框架直接显示法线颜色。
    const auto pixel = perturb_surface(payload, false);
    return pixel.normal * 255.f;
}

int main(int argc, const char** argv)
{
    std::vector<Triangle*> TriangleList;

    float angle = 140.0;
    bool command_line = false;

    std::string filename = "output.png";
    objl::Loader Loader;
    std::string obj_path = "../models/spot/";

    // Load .obj File
    bool loadout = Loader.LoadFile("../models/spot/spot_triangulated_good.obj");
    for(auto mesh:Loader.LoadedMeshes)
    {
        for(int i=0;i<mesh.Vertices.size();i+=3)
        {
            Triangle* t = new Triangle();
            for(int j=0;j<3;j++)
            {
                t->setVertex(j,Vector4f(mesh.Vertices[i+j].Position.X,mesh.Vertices[i+j].Position.Y,mesh.Vertices[i+j].Position.Z,1.0));
                t->setNormal(j,Vector3f(mesh.Vertices[i+j].Normal.X,mesh.Vertices[i+j].Normal.Y,mesh.Vertices[i+j].Normal.Z));
                t->setTexCoord(j,Vector2f(mesh.Vertices[i+j].TextureCoordinate.X, mesh.Vertices[i+j].TextureCoordinate.Y));
            }
            TriangleList.push_back(t);
        }
    }

    rst::rasterizer r(700, 700);

    auto texture_path = "hmap.jpg";
    r.set_texture(Texture(obj_path + texture_path));

    std::function<Eigen::Vector3f(fragment_shader_payload)> active_shader = phong_fragment_shader;

    if (argc >= 2)
    {
        command_line = true;
        filename = std::string(argv[1]);

        if (argc == 3 && std::string(argv[2]) == "texture")
        {
            std::cout << "Rasterizing using the texture shader\n";
            active_shader = texture_fragment_shader;
            texture_path = "spot_texture.png";
            r.set_texture(Texture(obj_path + texture_path));
        }
        else if (argc == 3 && std::string(argv[2]) == "normal")
        {
            std::cout << "Rasterizing using the normal shader\n";
            active_shader = normal_fragment_shader;
        }
        else if (argc == 3 && std::string(argv[2]) == "phong")
        {
            std::cout << "Rasterizing using the phong shader\n";
            active_shader = phong_fragment_shader;
        }
        else if (argc == 3 && std::string(argv[2]) == "bump")
        {
            std::cout << "Rasterizing using the bump shader\n";
            active_shader = bump_fragment_shader;
        }
        else if (argc == 3 && std::string(argv[2]) == "displacement")
        {
            std::cout << "Rasterizing using the bump shader\n";
            active_shader = displacement_fragment_shader;
        }
    }

    Eigen::Vector3f eye_pos = {0,0,10};

    r.set_vertex_shader(vertex_shader);
    r.set_fragment_shader(active_shader);

    int key = 0;
    int frame_count = 0;

    if (command_line)
    {
        r.clear(rst::Buffers::Color | rst::Buffers::Depth);
        r.set_model(get_model_matrix(angle));
        r.set_view(get_view_matrix(eye_pos));
        r.set_projection(get_projection_matrix(45.0, 1, 0.1, 50));

        r.draw(TriangleList);
        cv::Mat image(700, 700, CV_32FC3, r.frame_buffer().data());
        image.convertTo(image, CV_8UC3, 1.0f);
        cv::cvtColor(image, image, cv::COLOR_RGB2BGR);

        cv::imwrite(filename, image);

        return 0;
    }

    while(key != 27)
    {
        r.clear(rst::Buffers::Color | rst::Buffers::Depth);

        r.set_model(get_model_matrix(angle));
        r.set_view(get_view_matrix(eye_pos));
        r.set_projection(get_projection_matrix(45.0, 1, 0.1, 50));

        //r.draw(pos_id, ind_id, col_id, rst::Primitive::Triangle);
        r.draw(TriangleList);
        cv::Mat image(700, 700, CV_32FC3, r.frame_buffer().data());
        image.convertTo(image, CV_8UC3, 1.0f);
        cv::cvtColor(image, image, cv::COLOR_RGB2BGR);

        cv::imshow("image", image);
        cv::imwrite(filename, image);
        key = cv::waitKey(10);

        if (key == 'a' )
        {
            angle -= 0.1;
        }
        else if (key == 'd')
        {
            angle += 0.1;
        }

    }
    return 0;
}
