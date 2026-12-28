FROM ros:jazzy

WORKDIR /app

# Копіюємо джерела ядра та робочий простір ROS 2
COPY CMakeLists.txt /app/
COPY include/ /app/include/
COPY src/ /app/src/
COPY ros2/ /app/ros2/

# Збираємо ROS 2 packages із вказівкою --base-paths ros2
RUN . /opt/ros/jazzy/setup.sh && \
    colcon build --base-paths ros2

# Точка входу: джерело оточення та exec запуску launch
ENTRYPOINT ["/bin/bash", "-c", "source install/setup.bash && exec ros2 launch core_adapter_ros onboard.launch.py"]
