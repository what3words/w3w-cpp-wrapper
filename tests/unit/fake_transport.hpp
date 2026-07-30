#pragma once

#include <deque>
#include <stdexcept>
#include <utility>
#include <vector>

#include <what3words/transport.hpp>

class FakeTransport final : public what3words::Transport {
  public:
    void enqueue(what3words::HttpResponse response) { responses_.push_back(std::move(response)); }

    [[nodiscard]] what3words::HttpResponse
    get(const what3words::HttpRequest& request) const override {
        requests_.push_back(request);
        if (responses_.empty()) {
            throw std::logic_error("FakeTransport has no queued response");
        }
        auto response = std::move(responses_.front());
        responses_.pop_front();
        return response;
    }

    [[nodiscard]] const std::vector<what3words::HttpRequest>& requests() const { return requests_; }

    [[nodiscard]] const what3words::HttpRequest& last_request() const {
        if (requests_.empty()) {
            throw std::logic_error("FakeTransport has no requests");
        }
        return requests_.back();
    }

  private:
    mutable std::deque<what3words::HttpResponse> responses_;
    mutable std::vector<what3words::HttpRequest> requests_;
};
