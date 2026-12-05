# Repository Guidelines

## Project Structure & Module Organization

This ROS 2 Humble workspace targets RoboMaster sentry navigation on the physical robot. Packages under `src/rm_driver` handle Livox and HiPNUC devices; `src/rm_localization`, `src/rm_perception`, and `src/rm_navigation` provide localization, sensing, and Nav2 components. `src/rm_nav_bringup` contains the real-robot launch file, `config/reality/` parameters, maps, PCD files, RViz layouts, and the robot model. Some dependencies are Git submodules; clone with `git clone --recursive` and keep submodule changes intentional.

## Build, Test, and Development Commands

Use Ubuntu 22.04 and ROS 2 Humble. From the workspace root:

```sh
source /opt/ros/humble/setup.bash
rosdep install -r --from-paths src --ignore-src --rosdistro $ROS_DISTRO -y
colcon build --symlink-install
source install/setup.bash
ros2 launch rm_nav_bringup bringup_real.launch.py world:=YOUR_MAP mode:=mapping
```

`rosdep` installs ROS dependencies, and `colcon` builds the workspace. Source the overlay in each new shell. To build one package, use `colcon build --packages-select <package_name> --symlink-install`.

## Coding Style & Naming Conventions

Follow the surrounding package: four-space indentation in Python launch files and two-space indentation in C++ sources. Use `snake_case` for package names, files, parameters, and launch arguments; use `PascalCase` for C++ classes. Keep robot parameters in `config/reality/` with `_real` filenames. Packages that declare `ament_lint_auto` run their configured formatting and lint checks during tests.

## Testing Guidelines

Run `colcon test --packages-select <package_name>` and then `colcon test-result --verbose` for changed packages. There is no repository-wide coverage target. Add focused tests for runtime behavior; name Python tests `test_<feature>.py`. For launch changes, check `ros2 launch rm_nav_bringup bringup_real.launch.py --show-args` and verify the affected path on the robot when practical.

## Commit & Pull Request Guidelines

Recent commits use short prefixes such as `feat(scope):`, `perf:`, `docs:`, or `Build:`. Write an imperative subject and name the package when helpful. Pull requests should describe changed behavior, list build and test commands, link relevant issues, and include RViz captures for visible changes. Call out map, parameter, and submodule updates explicitly.
