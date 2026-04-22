#include "http_client.hpp"

#include <memory>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")
#endif

namespace {

#ifdef _WIN32

constexpr int kHttpResolveTimeoutMs = 300000;
constexpr int kHttpConnectTimeoutMs = 300000;
constexpr int kHttpSendTimeoutMs = 300000;
constexpr int kHttpReceiveTimeoutMs = 300000;

struct InternetHandleCloser {
    void operator()(void* handle) const {
        if (handle != nullptr) {
            WinHttpCloseHandle(static_cast<HINTERNET>(handle));
        }
    }
};

using InternetHandle = std::unique_ptr<void, InternetHandleCloser>;

std::wstring utf8_to_wide(const std::string& text) {
    if (text.empty()) {
        return L"";
    }
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    if (size <= 0) {
        throw std::runtime_error("Failed to convert UTF-8 to wide string");
    }
    std::wstring output(static_cast<std::size_t>(size), L'\0');
    if (MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, output.data(), size) <= 0) {
        throw std::runtime_error("Failed to convert UTF-8 to wide string");
    }
    output.resize(static_cast<std::size_t>(size - 1));
    return output;
}

struct UrlParts {
    std::wstring host;
    std::wstring path;
    INTERNET_PORT port = 0;
    bool secure = false;
};

UrlParts crack_url(const std::string& url) {
    std::wstring wide_url = utf8_to_wide(url);
    URL_COMPONENTS components {};
    components.dwStructSize = sizeof(components);
    components.dwSchemeLength = static_cast<DWORD>(-1);
    components.dwHostNameLength = static_cast<DWORD>(-1);
    components.dwUrlPathLength = static_cast<DWORD>(-1);
    components.dwExtraInfoLength = static_cast<DWORD>(-1);

    if (!WinHttpCrackUrl(wide_url.c_str(), 0, 0, &components)) {
        throw std::runtime_error("Failed to parse URL: " + url);
    }

    UrlParts parts;
    parts.host.assign(components.lpszHostName, components.dwHostNameLength);
    parts.path.assign(components.lpszUrlPath, components.dwUrlPathLength);
    if (components.dwExtraInfoLength > 0 && components.lpszExtraInfo != nullptr) {
        parts.path.append(components.lpszExtraInfo, components.dwExtraInfoLength);
    }
    parts.port = components.nPort;
    parts.secure = components.nScheme == INTERNET_SCHEME_HTTPS;
    return parts;
}

std::string read_response(HINTERNET request_handle) {
    std::string response;
    DWORD available_bytes = 0;
    do {
        available_bytes = 0;
        if (!WinHttpQueryDataAvailable(request_handle, &available_bytes)) {
            throw std::runtime_error("Failed to query response size");
        }
        if (available_bytes == 0) {
            break;
        }
        std::string buffer(available_bytes, '\0');
        DWORD bytes_read = 0;
        if (!WinHttpReadData(request_handle, buffer.data(), available_bytes, &bytes_read)) {
            throw std::runtime_error("Failed to read HTTP response");
        }
        buffer.resize(bytes_read);
        response += buffer;
    } while (available_bytes > 0);
    return response;
}

#endif

}  // namespace

std::string HttpClient::post_json(const std::string& url, const std::string& body) const {
#ifdef _WIN32
    const UrlParts parts = crack_url(url);

    InternetHandle session(WinHttpOpen(L"LLM-TRPG/1.0",
                                       WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                       WINHTTP_NO_PROXY_NAME,
                                       WINHTTP_NO_PROXY_BYPASS,
                                       0));
    if (!session) {
        throw std::runtime_error("Failed to open WinHTTP session");
    }

    InternetHandle connection(WinHttpConnect(static_cast<HINTERNET>(session.get()),
                                             parts.host.c_str(),
                                             parts.port,
                                             0));
    if (!connection) {
        throw std::runtime_error("Failed to connect to host");
    }

    const DWORD flags = parts.secure ? WINHTTP_FLAG_SECURE : 0;
    InternetHandle request(WinHttpOpenRequest(static_cast<HINTERNET>(connection.get()),
                                              L"POST",
                                              parts.path.c_str(),
                                              nullptr,
                                              WINHTTP_NO_REFERER,
                                              WINHTTP_DEFAULT_ACCEPT_TYPES,
                                              flags));
    if (!request) {
        throw std::runtime_error("Failed to open HTTP request");
    }

    if (!WinHttpSetTimeouts(static_cast<HINTERNET>(request.get()),
                            kHttpResolveTimeoutMs,
                            kHttpConnectTimeoutMs,
                            kHttpSendTimeoutMs,
                            kHttpReceiveTimeoutMs)) {
        throw std::runtime_error("Failed to configure HTTP timeouts");
    }

    const std::wstring headers = L"Content-Type: application/json\r\n";
    if (!WinHttpSendRequest(static_cast<HINTERNET>(request.get()),
                            headers.c_str(),
                            static_cast<DWORD>(headers.size()),
                            reinterpret_cast<LPVOID>(const_cast<char*>(body.data())),
                            static_cast<DWORD>(body.size()),
                            static_cast<DWORD>(body.size()),
                            0)) {
        throw std::runtime_error("Failed to send HTTP request");
    }

    if (!WinHttpReceiveResponse(static_cast<HINTERNET>(request.get()), nullptr)) {
        throw std::runtime_error("Failed to receive HTTP response");
    }

    DWORD status_code = 0;
    DWORD status_code_size = sizeof(status_code);
    if (!WinHttpQueryHeaders(static_cast<HINTERNET>(request.get()),
                             WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX,
                             &status_code,
                             &status_code_size,
                             WINHTTP_NO_HEADER_INDEX)) {
        throw std::runtime_error("Failed to read HTTP status code");
    }

    const std::string response = read_response(static_cast<HINTERNET>(request.get()));
    if (status_code < 200 || status_code >= 300) {
        throw std::runtime_error("HTTP request failed with status " + std::to_string(status_code) +
                                 ": " + response);
    }
    return response;
#else
    (void)url;
    (void)body;
    throw std::runtime_error("This demo currently supports HTTP only on Windows builds.");
#endif
}
