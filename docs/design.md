# OpenGL 3D 线段抗锯齿设计文档

## 1. 目标

项目采用“CPU 生成 3D 条带几何 + GPU 使用高斯 Alpha 纹理衰减”的方式渲染抗锯齿线段。

与原始 2D 方案相比，当前版本重点解决以下问题：
- 线段位于 3D 世界空间中
- 相机具有位置和朝向
- 投影矩阵采用正交投影
- 条带扩展方向必须与摄像机视线正交
- 物体旋转时，条带扩展平面必须连续稳定，不能突变

## 2. 核心设计

每条 3D 线段由两个端点 `P0`、`P1` 定义。构建条带时：

1. 先使用 `model` 矩阵把局部端点变换到世界空间。
2. 计算世界空间中的线段切线 `T = normalize(P1 - P0)`。
3. 取摄像机视线方向 `V = camera.forward()`。
4. 使用 `cross(V, T)` 作为条带扩展方向。
5. 若 `V` 与 `T` 近乎平行，则退化回退到 `camera.up` 或 `camera.right`，避免数值不稳定。
6. 得到的扩展方向同时正交于线段方向与摄像机视线方向。
7. 用该方向对线段左右偏移半个线宽，生成四个顶点的条带。

这样处理后，模型旋转时只要每帧用当前 `model` 变换结果重新生成条带，就能保证扩展方向与当前视角一致，不会出现突然翻面。

## 3. 模块划分

### `opengl_lines_core`

- `Math3D`：提供 `Vec3`、`Vec4`、`Mat4`、矩阵乘法、正交投影、`lookAt` 等基础数学功能
- `Camera`：描述摄像机位置、目标点和上方向，并提供 `forward/right/up/viewMatrix`
- `LineMesh`：输入 3D 线段或折线、`model` 矩阵和摄像机，输出条带网格
- `GaussianTexture`：生成 1D 高斯透明度查找表

### `opengl_lines_app`

- `Application`：创建窗口、构造摄像机、模型旋转矩阵和正交投影矩阵
- `Renderer`：上传 3D 顶点、设置 `viewProjection` uniform、执行绘制
- `ShaderProgram`：加载和编译外部 shader

## 4. 类图

```mermaid
classDiagram
    namespace ogl_lines {
        class Vec3 {
            +float x
            +float y
            +float z
        }

        class Vec4 {
            +float x
            +float y
            +float z
            +float w
        }

        class Mat4 {
            +array~float,16~ data
        }

        class Camera {
            +Vec3 position
            +Vec3 target
            +Vec3 up
            +forward() Vec3
            +right() Vec3
            +actualUp() Vec3
            +viewMatrix() Mat4
        }

        class LineVertex {
            +Vec3 position
            +float side
        }

        class LineMesh {
            +vector~LineVertex~ vertices
            +vector~uint32_t~ indices
        }

        class LineStyle {
            +float width
            +LineCap cap
        }

        class LineCap {
            <<enumeration>>
            Butt
            Square
        }

        class Renderer {
            -unsigned int vao_
            -unsigned int vbo_
            -unsigned int ebo_
            -unsigned int program_
            -unsigned int gaussianTexture_
            -int viewportWidth_
            -int viewportHeight_
            +initialize(shaderDirectory: string) bool
            +resize(width: int, height: int) void
            +render(mesh: LineMesh, viewProjection: Mat4) void
        }

        class ShaderProgram {
            <<utility>>
            +buildShaderProgram(vertexPath: string, fragmentPath: string) unsigned int
        }

        class GaussianTexture {
            <<utility>>
            +buildGaussianAlphaLut(spec: GaussianTextureSpec) vector~float~
        }

        class LineMeshBuilder {
            <<utility>>
            +buildLineQuad(start: Vec3, end: Vec3, style: LineStyle, camera: Camera, model: Mat4) LineMesh
            +buildPolylineMesh(points: vector~Vec3~, style: LineStyle, camera: Camera, model: Mat4) LineMesh
            +buildBatchedLineMesh(polylines: vector~vector~Vec3~~, style: LineStyle, camera: Camera, model: Mat4) LineMesh
            +lineLength(start: Vec3, end: Vec3) float
        }

        class Application {
            <<process>>
            +runApplication() int
        }
    }

    LineVertex --> Vec3 : contains
    Camera --> Vec3 : uses
    Renderer --> LineMesh : renders
    Renderer --> Mat4 : consumes
    Renderer --> ShaderProgram : uses
    Renderer --> GaussianTexture : uses
    LineMeshBuilder --> Camera : depends on
    LineMeshBuilder --> Mat4 : depends on model
    Application --> Camera : configures
    Application --> Renderer : owns
    Application --> LineMeshBuilder : rebuilds mesh via
```

## 5. 组件图

```mermaid
flowchart LR
    User[用户]
    App[Application]
    CameraComp[Camera]
    ModelComp[Model Matrix]
    ProjectionComp[Orthographic Projection]
    MeshCore[3D LineMesh Builder]
    Gaussian[GaussianTexture LUT]
    Renderer[Renderer]
    ShaderLoader[ShaderProgram]
    ShaderFiles[shaders/line.vert + line.frag]
    GPU[OpenGL Driver / GPU]
    Tests[tests/test_main.cpp]

    User --> App
    App --> CameraComp
    App --> ModelComp
    App --> ProjectionComp
    App --> MeshCore
    App --> Renderer
    CameraComp --> MeshCore
    ModelComp --> MeshCore
    CameraComp --> ProjectionComp
    ProjectionComp --> Renderer
    MeshCore --> Renderer
    Renderer --> Gaussian
    Renderer --> ShaderLoader
    ShaderLoader --> ShaderFiles
    Renderer --> GPU
    Tests --> MeshCore
    Tests --> CameraComp
```

## 6. 渲染流程

1. 应用层定义局部空间中的 3D 线段或折线。
2. 每帧根据动画或交互更新 `model` 矩阵。
3. `LineMesh` 使用 `model` 把端点变换到世界空间。
4. `LineMesh` 基于世界空间线段方向与摄像机视线方向生成条带扩展方向。
5. CPU 生成四顶点条带和索引。
6. `Renderer` 将顶点上传到 GPU。
7. 顶点着色器使用 `viewProjection` 矩阵将 3D 顶点变换到裁剪空间。
8. 片元着色器根据 `side` 对高斯纹理采样，计算平滑 alpha。
9. 开启透明混合后得到抗锯齿线段边缘。

## 7. 为什么这样设计

- 在世界空间扩展条带：便于直接考虑相机朝向和模型旋转
- 用摄像机视线约束扩展方向：确保条带始终面向观察平面
- `model` 变换后再扩展：避免物体旋转时条带方向与视觉结果不一致
- 正交投影单独处理：清楚区分几何生成逻辑与最终投影逻辑
- 算法层与渲染层分离：便于对几何稳定性做单元测试

## 8. 当前限制

- 当前线宽以世界单位表示，不是屏幕像素恒定宽度
- 折线连接处仍采用多段条带拼接，尚未实现 `miter`、`bevel`、`round join`
- 当线段方向几乎与视线重合时，当前方案使用相机局部基向量回退，视觉上稳定但样式仍可继续优化

## 9. 测试策略

当前测试覆盖：
- 高斯 LUT 单调性
- 3D 线段长度计算
- 方形端点帽扩展
- 折线和批量网格拼接
- 条带扩展方向与摄像机视线正交
- 模型旋转后条带宽度保持稳定

## 10. 后续迭代建议

1. 将线宽改为屏幕空间像素宽度
2. 引入 `miter`、`bevel`、`round join`
3. 引入 `round cap`
4. 增加相机绕物体旋转时的图像回归测试
