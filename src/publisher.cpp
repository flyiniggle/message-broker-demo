#include <amqpcpp.h>
#include <amqpcpp/linux_tcp.h>
#include <amqpcpp/libevent.h>
#include <amqpcpp/linux_tcp/tcpchannel.h>
#include <amqpcpp/linux_tcp/tcpconnection.h>
#include <event2/event.h>

#include <iostream>
#include <random>
#include <string>

struct Context {
  AMQP::TcpChannel* channel;
  event* timer;
  int seq = 0;
  std::mt19937 rng{std::random_device{}()};
};

void onTick(evutil_socket_t, short, void *arg) {
  auto* ctx = static_cast<Context *>(arg);

  static const char *names[] = {"IDLE", "RUNNING", "ERROR"};
  std::uniform_int_distribution<int> pick(0, 2);
  const char *state = names[pick(ctx->rng)];

  std::string payload = std::string(R"({"type":"state", "state":")") + state +
                        R"(","seq":)" + std::to_string(ctx->seq++) + "}";

  ctx->channel->publish("state", "demo.state", payload);
  std::cout << "[publisher] sent " << payload << std::endl;

  timeval interval{1, 0}; // 1s: re-arm the timer
  event_add(ctx->timer, &interval);
}

int main() {
  event_base* loop = event_base_new(); // the event loop
  AMQP::LibEventHandler handler(loop); // AMQP-CPP's socket layer
  AMQP::TcpConnection connection(&handler,
                                 AMQP::Address("amqp://guest:guest@rabbitmq/"));
  AMQP::TcpChannel channel(&connection);

  Context ctx;
  ctx.channel = &channel;

  channel.onError([](const char *msg) { // [](){} = lambda; [] captures nothing
    std::cerr << "[amqp error] " << msg << std::endl;
  });

  // AMQP is asynchronous: this fires once the connection + channel are open.
  channel.onReady([&ctx, loop, &channel]() { // [&x] = capture by reference
    std::cout << "[publisher] connected" << std::endl;
    channel.declareExchange("state", AMQP::topic, AMQP::durable);
    ctx.timer = evtimer_new(loop, onTick, &ctx);
    timeval now{0, 0};
    event_add(ctx.timer, &now); // fire once immediately
  });

  event_base_loop(loop, 0); // blocks forever; callbacks do the work
  return 0;
}