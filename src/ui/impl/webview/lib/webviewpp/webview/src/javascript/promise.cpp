#include <core/basewindow.hpp>
#include <javascript/promise.hpp>

Webview::Promise::Promise(Webview::BaseWindow &parent, std::uint32_t id) : id(id), parent(parent) {}

void Webview::Promise::discard() const
{
    resolve(nullptr);
}

void Webview::Promise::resolve(const nlohmann::json &result) const
{
    parent.runCode(BaseWindow::getResolveCall(id, result));
}