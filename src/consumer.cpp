#include <amqpcpp.h>
#include <amqpcpp/linux_tcp.h>
#include <amqpcpp/libevent.h>
#include <event2/event.h>

#include <iostream>
#include <string>

int main() {
  event_base *loop = event_base_new();
  AMQP::LibEventHandler handler(loop);
  AMQP::TcpConnection connection(&handler,
                                 AMQP::Address("amqp://guest:guest@rabbitmq/"));
  AMQP::TcpChannel channel(&connection);

  channel.onError([](const char *msg) {
    std::cerr << "[amqp error] " << msg << std::endl;
  });

  channel.onReady([&channel]() {
    std::cout << "[consumer] connected" << std::endl;

    channel.declareExchange("state", AMQP::topic, AMQP::durable);

    channel.declareQueue("state-consumer", AMQP::durable)
        .onSuccess([](const std::string &name, uint32_t queued,
                      uint32_t consumers) {
          std::cout << "[consumer] queue " << name << " ready (" << queued
                    << " waiting, " << consumers << " consumers)" << std::endl;
        })
        .onError([](const char *err) {
          std::cerr << "[consumer] queue error: " << err << std::endl;
        });

    channel.bindQueue("state", "state-consumer", "*.state");

    channel.consume("state-consumer")
        .onReceived([](const AMQP::Message &message, uint64_t deliveryTag,
                       bool redelivered) {
          std::string body(message.body(), message.bodySize());
          std::cout << "[consumer] got " << body << std::endl;
        });
  });

  event_base_loop(loop, 0);
  return 0;
}