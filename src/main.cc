#include <chrono>
#include <fcntl.h>
#include <iostream>
#include <span>
#include <string>
#include <string_view>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#include "book/naive_book.hh"
#include "consumer/type_counter.hh"
#include "parser/parser.hh"
#include "utils/utils.hh"

template <MessageConsumer C> static void run(std::span<const std::byte> data, C &consumer) {
    auto timeBeforeParsing = std::chrono::steady_clock::now();
    size_t parsedBytes = parse(data, consumer);
    auto timeAfterParsing = std::chrono::steady_clock::now();

    auto timeTotalParsing =
        std::chrono::duration_cast<std::chrono::nanoseconds>(timeAfterParsing - timeBeforeParsing)
            .count();

    consumer.report();
    std::cout << "total parsed : " << parsedBytes << " bytes.\n";
    std::cerr << "in " << timeTotalParsing << " nanoseconds.\n";
}

int main(int argc, char **argv) {
    std::string filename;
    std::string mode = "count";

    if (argc > 1) {
        std::vector<std::string_view> args(argv + 1, argv + argc);
        if (args[0] == "-h") {
            utils_print_help();
            return 0;
        }
        for (size_t i = 0; i < args.size(); i++) {
            if (args[i] == "-f" && i + 1 < args.size()) {
                filename = args[i + 1];
            } else if (args[i] == "-m" && i + 1 < args.size()) {
                mode = args[i + 1];
            }
        }
    } else {
        utils_print_help();
        return 1;
    }

    // reading logic

    int fd = open(filename.data(), O_RDONLY);
    if (fd == -1) {
        std::cerr << "file does not exist / open error\n";
        return 1;
    }

    struct stat st;
    if (fstat(fd, &st) == -1) {
        std::cerr << "fstat error\n";
        close(fd);
        return 1;
    }

    std::vector<std::byte> buf(st.st_size);
    size_t readDataCounter = 0;
    while (readDataCounter < buf.size()) {
        ssize_t sizeRead = read(fd, buf.data() + readDataCounter, buf.size() - readDataCounter);
        if (sizeRead == 0)
            break;
        else if (sizeRead == -1) {
            std::cerr << "reading error!\n";
            close(fd);
            return 1;
        }
        readDataCounter += sizeRead;
    }
    close(fd);

    if (readDataCounter != buf.size()) {
        std::cerr << "Wrong amount of data read: expected " << buf.size() << " bytes, got "
                  << readDataCounter << " bytes.\n";
        return 1;
    }

    std::span<const std::byte> data(buf);

    // parsing logic

    if (mode == "count") {
        TypeCounter consumer;
        run(data, consumer);
    } else if (mode == "book") {
        NaiveBook book;
        run(data, book);
    } else {
        std::cerr << "unknown mode: " << mode << "\n";
        return 1;
    }
}
