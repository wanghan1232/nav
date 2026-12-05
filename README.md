# RoboMaster 哨兵实车导航

深圳北理莫斯科大学北极熊战队的 ROS 2 Humble 哨兵导航工作区。实车链路使用 Livox Mid360、Super-LIO 和 Nav2；上车前须核对网络、传感器外参、地图和底盘速度接口。

当前开发进展、验证记录与待办事项见 [项目进度与交接](PROJECT_HANDOFF.md)。

## 导航链路

```mermaid
flowchart LR
  L[Livox Mid360 点云] --> S[Super-LIO]
  I[Livox 内置 IMU] --> S
  S -->|/lio/imu/odom| B[super_lio_nav_bridge]
  B -->|/Odometry 与 TF| N[Nav2 / MPPI]
  L --> G[地面分割]
  G -->|障碍物点云| N
  M[实车地图] --> N
  N -->|/cmd_vel| C[车体控制端]
```

## 环境与构建

开发环境为 Ubuntu 22.04 和 ROS 2 Humble。克隆时初始化子模块：

```sh
git clone --recursive https://github.com/LihanChen2004/PB_RMSimulation.git
cd PB_RMSimulation
source /opt/ros/humble/setup.bash
rosdep install -r --from-paths src --ignore-src --rosdistro $ROS_DISTRO -y
colcon build --symlink-install
source install/setup.bash
```

`src/rm_driver/Livox-SDK2` 会随 `livox_ros_driver2` 一同编译，无需单独安装 SDK。

## 实车启动

启动时必须提供 `world`，它是实车地图的文件名前缀，不带扩展名。仓库不附带场地地图。以下命令均从工作区根目录运行；每个新终端先执行 `source /opt/ros/humble/setup.bash` 和 `source install/setup.bash`。

### SLAM Toolbox 建图与保存

`mode:=mapping` 启动 SLAM Toolbox 异步建图，同时启动 Nav2：

```sh
ros2 launch rm_nav_bringup bringup_real.launch.py world:=YOUR_MAP mode:=mapping
```

在 RViz 中观察 `/map`，让机器人覆盖需要导航的区域并完成闭环。地图满意后保持建图程序运行，在另一个已加载工作区环境的终端保存两种地图格式：

```sh
# 供 SLAM Toolbox 定位使用：生成 YOUR_MAP.posegraph 和 YOUR_MAP.data
ros2 service call /slam_toolbox/serialize_map slam_toolbox/srv/SerializePoseGraph \
  "{filename: '$PWD/src/rm_nav_bringup/map/YOUR_MAP'}"

# 供 AMCL 定位使用：生成 YOUR_MAP.yaml 和地图图像
ros2 run nav2_map_server map_saver_cli \
  -f "$PWD/src/rm_nav_bringup/map/YOUR_MAP"
```

检查文件确实生成后再结束建图。`YOUR_MAP` 在启动和保存命令中必须一致；更换场地名称时替换所有命令中的该前缀。AMCL 本身只定位，不建图。

### 使用已有地图定位与导航

SLAM Toolbox 定位需要 `src/rm_nav_bringup/map/<world>.posegraph` 和同名前缀的 `.data` 文件：

```sh
ros2 launch rm_nav_bringup bringup_real.launch.py \
  world:=YOUR_MAP mode:=nav localization:=slam_toolbox
```

AMCL 定位需要 `src/rm_nav_bringup/map/<world>.yaml` 和 YAML 引用的地图图像：

```sh
ros2 launch rm_nav_bringup bringup_real.launch.py \
  world:=YOUR_MAP mode:=nav localization:=amcl
```

AMCL 启动后，在 RViz 用 **2D Pose Estimate** 给出机器人在地图中的初始位置和朝向，确认定位稳定后再下发导航目标。SLAM Toolbox 定位在启动文件中默认使用 `map_start_pose: [0, 0, 0]`；从其他位置启动时，也需设置正确的初始位姿。可用 `ros2 topic hz /scan` 和 `ros2 run tf2_ros tf2_echo map base_link` 检查扫描与定位变换。

`lio_rviz:=True` 显示 Super-LIO，`nav_rviz:=True` 显示 Nav2。第三种定位方式 `localization:=icp` 需要 `src/rm_nav_bringup/PCD/<world>.pcd`；Super-LIO 保存 PCD 的选项在 [`super_lio_real.yaml`](src/rm_nav_bringup/config/reality/super_lio_real.yaml) 中。

## 上车前核对

- 在 [`driver_params_real.yaml`](src/rm_nav_bringup/config/reality/driver_params_real.yaml) 中确认主机与雷达 IP、端口和雷达外参。启动文件会据此生成 Livox 所需的临时 JSON。
- 独立 HiPNUC IMU 默认关闭；启用时检查串口、波特率和话题。当前 Super-LIO 使用 `/livox/imu`，不会自动改用 `/hipnuc/imu`。`imu_complementary_filter` 会生成 `/imu/data`，但定位链路不使用该输出。
- IMU 与 `base_link` 重合，`lio.extrinsic.odom_robo` 已设为零。雷达外参仍需实测，并同步核对 [`super_lio_real.yaml`](src/rm_nav_bringup/config/reality/super_lio_real.yaml)、[`measurement_params_real.yaml`](src/rm_nav_bringup/config/reality/measurement_params_real.yaml) 和驱动参数。地面分割的 `sensor_height` 位于 [`segmentation_real.yaml`](src/rm_nav_bringup/config/reality/segmentation_real.yaml)。
- 在 [`nav2_params_real.yaml`](src/rm_nav_bringup/config/reality/nav2_params_real.yaml) 中核对车体尺寸、速度限制和代价地图。Nav2 使用 `base_link` 和 Humble 版 MPPI 全向运动模型；当前 MPPI 平移速度上限为 0.5 m/s、角速度上限为 1.0 rad/s，均为待实测调整的初始值。控制器命令经 velocity smoother 输出到 `/cmd_vel`，由车体控制端接收。

上车后检查 `/livox/lidar`、`/livox/imu`、`/lio/imu/odom`、`/Odometry` 的频率，以及 `map→odom→base_link` TF 链。实车数据流、定位稳定性和底盘行驶行为尚未验证。

## 本地验证状态

2026-12-05 定向构建和 `rm_nav_bringup` 的 2 项测试通过；独立 `controller_server` 的 `configure` 检查确认 MPPI 与 7 个评分器加载成功。此前 `bringup_real.launch.py --show-args` 检查通过。`rm_navigation` 的完整测试仍有格式检查错误；当前环境无法访问 XML schema，导致其 XML 检查失败。上述检查未覆盖实车硬件。可从工作区运行：

```sh
colcon test --packages-select rm_nav_bringup
colcon test-result --test-result-base build/rm_nav_bringup --verbose
ros2 launch rm_nav_bringup bringup_real.launch.py --show-args
```

## 来源与许可

Super-LIO 源码遵循其目录内的 GPLv3 许可。导航框架基于[中南大学 FYT 战队的哨兵上位机算法](https://github.com/baiyeweiguang/CSU-RM-Sentry)修改。
