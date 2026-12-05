# 项目进度与交接

更新日期：2026-12-05

## 目标与工作范围

当前目标是补全 **实车导航** 的驱动、里程计和 Nav2 接口。仓库已移除自有仿真资源；`map/` 与 `PCD/` 当前只有目录占位文件，实车地图需另行提供。

## 已完成的改动

- `src/rm_driver/` 已纳入 Livox ROS 2 驱动、Livox SDK2、HiPNUC IMU 及其依赖。雷达源码取自 `/home/han/mei_lidar/livox_ws`（原提供的 `/home/han/livox_ws` 不存在）；SDK 和 IMU 源码分别取自 `/home/han/Livox-SDK2`、`/home/han/imu_ros2_driver`。Livox 驱动现在随包编译仓库内的 SDK，无需向 `/usr/local` 单独安装。
- 实车雷达网络、发布格式和独立 IMU 串口参数集中在 [`driver_params_real.yaml`](src/rm_nav_bringup/config/reality/driver_params_real.yaml)。实车启动文件读取该 YAML，并生成 Livox 驱动所需的临时 JSON；原 `config/reality/MID360_config.json` 已删除。独立 HiPNUC IMU 默认关闭；当前导航仍使用 Livox 内置 IMU。
- `src/rm_localization/` 中原 Fast-LIO、Point-LIO 子模块已移除，加入从 `/home/han/Super-LIO` 复制的 `basic` 和 `super_lio` 包，保留来源目录中的本地源码修改。Super-LIO 的 GPLv3 许可证随源码保存在包目录。
- [`bringup_real.launch.py`](src/rm_nav_bringup/launch/bringup_real.launch.py) 启动 Super-LIO。用户确认 IMU 坐标系与 `base_link` 重合，实车 `lio.extrinsic.odom_robo` 已设为零。[`super_lio_nav_bridge.py`](src/rm_nav_bringup/src/super_lio_nav_bridge.py) 订阅 `/lio/imu/odom`，将世界系线速度转到 `base_link`，发布 Nav2 使用的 `/Odometry` 和 `odom→base_link` TF；桥接逻辑假定机器人无俯仰、侧倾。Nav2 的 `robot_base_frame` 为 `base_link`。
- `fake_vel_transform` 已删除，实车 Nav2 输出 `/cmd_vel`，由车体控制端接收。`imu_complementary_filter` 仍启动并发布 `/imu/data`，但当前 Super-LIO 直接订阅 `/livox/imu`，导航链路不使用该滤波结果。
- `costmap_converter` 已从官方仓库恢复到原锁定提交 `fdb7cdb`，并修正 `.gitmodules` 的失效 URL；`teb_local_planner` 已恢复到原锁定的 Humble 提交 `630a22e`。两者此前已编译，但当前实车控制器不再使用 TEB，相关源码与子模块尚未移除。
- [`nav2_params_real.yaml`](src/rm_nav_bringup/config/reality/nav2_params_real.yaml) 的 `FollowPath` 已切换至 `nav2_mppi_controller::MPPIController`，使用 Humble 版 `motion_model: "Omni"` 和 7 个评分器；`rm_nav_bringup/package.xml` 已声明运行依赖。控制频率为 20 Hz，预测步长 0.05 s、时域 2 s；0.5 m/s 平移和 1.0 rad/s 转向上限只是待实测的低速初始值。
- 已删除 `src/rm_simulation/`、`bringup_sim.launch.py`、`config/simulation/`、仿真 URDF、展示素材、开发容器配置，以及 RMUL/RMUC 示例地图和点云。未改动第三方子模块中的示例。实车启动要求显式提供 `world`。
- 实车 ICP 启动路径已指向 `config/reality/icp_registration_real.yaml`；Mid360 网格已移入 `rm_nav_bringup/meshes/` 并随包安装。Nav2 子启动文件不再默认引用 RMUL 地图，其时钟参数默认值设为 `false`。

## 已验证与尚未验证

**2026-12-05**：`rm_nav_bringup` 定向构建和 2 项测试通过；MPPI 配置通过 YAML 解析，所选评分器与本机 Humble 插件清单一致。独立启动 `controller_server` 并执行 `configure` 成功，日志确认 `FollowPath` 加载 MPPI 和全部 7 个评分器。此前 `bringup_real.launch.py --show-args`、实车 URDF 展开及 Mid360 网格安装检查通过。驱动、`basic`、`super_lio`、`rm_navigation`、`costmap_converter` 和 TEB 相关包此前通过定向构建；`costmap_converter` 测试通过，TEB 两包未注册测试。`rm_navigation` 完整测试仍有格式检查错误，XML schema 检查因环境访问受限而失败。**尚未接入实车验证**传感器数据流、TF、定位精度、控制频率、速度噪声和 Nav2 行驶行为。

## 下一步：只针对实车

1. 核对网卡 IP、雷达 IP 和串口。当前工作文件中的主机 IP 为 `192.168.1.24`、雷达 IP 为 `192.168.1.135`；雷达 IP 与暂存区版本不同，提交前需确认实际值。独立 IMU 如需参与导航，还需明确是否替换 Livox IMU，不能同时将两路数据当作同一传感器输入。
2. 用户确认 IMU 与 `base_link` 重合，`lio.extrinsic.odom_robo` 已设为零。雷达外参暂不调整，待重新测量后统一核对 [`super_lio_real.yaml`](src/rm_nav_bringup/config/reality/super_lio_real.yaml) 的 `lio.extrinsic.lidar_imu`、[`measurement_params_real.yaml`](src/rm_nav_bringup/config/reality/measurement_params_real.yaml) 的 `base_link→livox_frame`，以及驱动中的雷达外参。目前这几处数值不能视为已校准。
3. 准备实车栅格地图、`.posegraph` 或 PCD，按定位方式放入 `map/`、`PCD/`，启动时传入同名 `world`。当前仓库不附带可用地图。
4. 上车后检查 `/livox/lidar`、`/livox/imu`、`/lio/imu/odom`、`/Odometry` 的频率及 `map→odom→base_link` TF 链；用实车地图验证 MPPI 的 20 Hz 控制循环、代价地图、`/cmd_vel_nav→/cmd_vel` 到车体控制端的连接，以及速度噪声和延迟。按实测底盘限速调整 MPPI 与 velocity smoother，并评估 `min_y_velocity_threshold: 0.1` 对低速横移的影响。
5. 提交前运行 `git status --short`：当前驱动文件及旧子模块删除已有暂存内容，仿真清理仍在工作区，Super-LIO 源码、桥接脚本、测试和本交接文档仍未跟踪。不要覆盖已有暂存区改动；此前讨论的清空 Git 历史尚未执行，也不属于本次工作。
