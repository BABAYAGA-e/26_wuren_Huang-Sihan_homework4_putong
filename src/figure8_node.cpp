#include <chrono>
#include <memory>
#include <cmath>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"

using namespace std::chrono_literals;

class Figure8Node : public rclcpp::Node
{
public:
  Figure8Node() : Node("figure8_node")
  {
    // ① 声明并读取参数（YAML 写了就用 YAML 的，没写就用这里的默认值）
    linear_velocity_  = this->declare_parameter<double>("linear_velocity", 2.0);
    angular_velocity_ = this->declare_parameter<double>("angular_velocity", 1.0);
    publish_period_   = this->declare_parameter<double>("publish_period", 0.05);

    // 走完一整圈用时 = 2π / 角速度；八字 = 一正一反两个整圈
    loop_time_ = 2.0 * M_PI / angular_velocity_;

    // ② 造一支对着 /turtle1/cmd_vel 的麦克风，发的是 Twist 速度指令
    publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel", 10);

    // ③ 设定时器，每 publish_period_ 秒发一次速度
    timer_ = this->create_wall_timer(
      std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::duration<double>(publish_period_)),
      std::bind(&Figure8Node::timer_callback, this));

    RCLCPP_INFO(this->get_logger(),
      "八字乌龟启动：线速度=%.2f, 角速度=%.2f, 每圈=%.2f秒",
      linear_velocity_, angular_velocity_, loop_time_);
  }

private:
  void timer_callback()
  {
    auto msg = geometry_msgs::msg::Twist();
    msg.linear.x  = linear_velocity_;                 // 一直向前
    msg.angular.z = direction_ * angular_velocity_;   // 方向决定画哪个圈
    publisher_->publish(msg);

    // 累计时间，走满一整圈就翻转方向 → 接着画另一半的 8 字
    elapsed_ += publish_period_;
    if (elapsed_ >= loop_time_) {
      direction_ = -direction_;
      elapsed_ = 0.0;
      RCLCPP_INFO(this->get_logger(), "一圈走完，切换方向");
    }
  }

  // 参数
  double linear_velocity_;
  double angular_velocity_;
  double publish_period_;
  double loop_time_;

  // 运行状态
  double elapsed_ = 0.0;
  int direction_ = 1;

  // 家当
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<Figure8Node>());
  rclcpp::shutdown();
  return 0;
}
