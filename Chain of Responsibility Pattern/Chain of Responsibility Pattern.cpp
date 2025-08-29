#include <iostream>
#include <fstream>
#include <string>
#include <memory>
#include <stdexcept>

// Типы сообщений
enum class Type {
    WARNING,
    ERROR,
    FATAL_ERROR,
    UNKNOWN
};

// Класс сообщения для логирования
class LogMessage {
private:
    Type m_type;
    std::string m_message;

public:
    LogMessage(Type type, const std::string& message)
        : m_type(type), m_message(message) {
    }

    Type type() const {
        return m_type;
    }

    const std::string& message() const {
        return m_message;
    }
};

// Базовый класс обработчика
class Handler {
protected:
    std::unique_ptr<Handler> nextHandler;

public:
    virtual ~Handler() = default;

    void setNext(std::unique_ptr<Handler> handler) {
        nextHandler = std::move(handler);
    }

    virtual void handle(const LogMessage& message) {
        if (nextHandler) {
            nextHandler->handle(message);
        }
    }
};

// Обработчик фатальных ошибок
class FatalErrorHandler : public Handler {
public:
    void handle(const LogMessage& message) override {
        if (message.type() == Type::FATAL_ERROR) {
            throw std::runtime_error(message.message());
        }
        else {
            Handler::handle(message);
        }
    }
};

// Обработчик ошибок
class ErrorHandler : public Handler {
private:
    std::string filePath;

public:
    explicit ErrorHandler(const std::string& path) : filePath(path) {}

    void handle(const LogMessage& message) override {
        if (message.type() == Type::ERROR) {
            std::ofstream file(filePath, std::ios::app);
            if (file.is_open()) {
                file << "ERROR: " << message.message() << std::endl;
            }
            else {
                std::cerr << "Failed to open error log file: " << filePath << std::endl;
            }
        }
        else {
            Handler::handle(message);
        }
    }
};

// Обработчик предупреждений
class WarningHandler : public Handler {
public:
    void handle(const LogMessage& message) override {
        if (message.type() == Type::WARNING) {
            std::cout << "WARNING: " << message.message() << std::endl;
        }
        else {
            Handler::handle(message);
        }
    }
};

// Обработчик неизвестных сообщений
class UnknownMessageHandler : public Handler {
public:
    void handle(const LogMessage& message) override {
        if (message.type() == Type::UNKNOWN) {
            throw std::runtime_error("Unhandled message: " + message.message());
        }
        else {
            Handler::handle(message);
        }
    }
};

// Функция для создания цепочки обработчиков
std::unique_ptr<Handler> createChain() {
    auto fatalHandler = std::make_unique<FatalErrorHandler>();
    auto errorHandler = std::make_unique<ErrorHandler>("errors.log");
    auto warningHandler = std::make_unique<WarningHandler>();
    auto unknownHandler = std::make_unique<UnknownMessageHandler>();

    // Строим цепочку в порядке приоритета
    warningHandler->setNext(std::move(unknownHandler));
    errorHandler->setNext(std::move(warningHandler));
    fatalHandler->setNext(std::move(errorHandler));

    return fatalHandler;
}

// Демонстрация использования
int main() {
    auto chain = createChain();

    // Создаем различные сообщения
    LogMessage warning(Type::WARNING, "Low disk space");
    LogMessage error(Type::ERROR, "Network connection lost");
    LogMessage fatalError(Type::FATAL_ERROR, "System crash imminent");
    LogMessage unknown(Type::UNKNOWN, "Some unknown message");

    try {
        chain->handle(warning);    // Выведет в консоль
        chain->handle(error);      // Запишет в файл
        chain->handle(fatalError); // Выбросит исключение
    }
    catch (const std::exception& e) {
        std::cerr << "Exception caught: " << e.what() << std::endl;
    }

    try {
        chain->handle(unknown);    // Выбросит исключение
    }
    catch (const std::exception& e) {
        std::cerr << "Exception caught: " << e.what() << std::endl;
    }

    return 0;
}