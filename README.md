# OpenGL Lines

根据 `spec.md` 生成的 C++ 项目骨架，当前版本已经从 2D 条带抗锯齿升级为 3D 世界空间线段抗锯齿。

项目的核心思路是：
- CPU 在世界空间中把一条 3D 线段扩展为一个四顶点条带
- 条带扩展方向同时正交于“线段方向”和“摄像机视线方向”
- GPU 使用高斯 Alpha 纹理对条带边缘做平滑衰减
- 顶点最终通过正交投影下的 `Projection * View` 矩阵进入裁剪空间

## 项目结构

- `include/opengl_lines`：公共头文件，包含 3D 数学、相机、线段网格与渲染接口
- `src`：核心算法与 OpenGL 演示程序
- `shaders`：独立的顶点/片元着色器
- `tests`：核心算法测试
- `docs/design.md`：设计说明、类图与组件图
- `third_party/glfw`：本地 `GLFW` 头文件与导入库
- `third_party/glew-2.3.1`：本地 `GLEW 2.3.1` 官方 release 源码

## 当前能力

- 支持 3D 世界坐标线段、折线和批量线段的条带生成
- 支持 `Butt` 与 `Square` 端点帽
- 支持相机位置、视线方向与正交投影
- 支持 `model` 变换后的 3D 线段扩展，避免物体旋转时条带方向错误
- 支持从独立 shader 文件加载着色器
- 支持核心几何与相机相关逻辑的单元测试

## 构建核心库与测试

```powershell
cmake -S . -B build -DOPENGL_LINES_BUILD_APP=OFF
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

## 构建演示程序

当前仓库已经包含本地 `GLFW`，并支持使用仓库内的 `GLEW` 构建产物。

第一次需要先编译本地 `GLEW`：

```powershell
cmake -S third_party/glew-2.3.1/build/cmake -B third_party/glew-release-build -G "Visual Studio 17 2022" -A x64 -DBUILD_UTILS=OFF -DBUILD_SHARED_LIBS=OFF
cmake --build third_party/glew-release-build --config Debug
cmake --build third_party/glew-release-build --config Release
```

然后构建主项目：

```powershell
cmake -S . -B build_full_local_deps
cmake --build build_full_local_deps --config Debug
```

运行演示程序：

```powershell
.\build_full_local_deps\Debug\opengl_lines_app.exe
```

## 演示内容

演示程序会在正交投影下绘制两组 3D 折线，并持续施加模型旋转。每一帧都会基于当前 `model` 变换结果和摄像机视线重新生成条带，因此线段在旋转过程中不会突然跳到错误的扩展平面。

## 后续建议

- 增加 `miter`、`bevel`、`round join`
- 增加 `round cap`
- 将线宽从世界单位扩展为屏幕像素恒定宽度
- 引入图像回归测试验证旋转过程中的抗锯齿稳定性
