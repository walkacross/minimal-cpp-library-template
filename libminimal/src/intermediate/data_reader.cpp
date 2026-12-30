#include <stdexcept>
#include <vector>
#include "libminimal/intermediate/data_io/data_reader.h"

namespace libminimal { namespace intermediate { namespace data {

namespace {

// timestamp, open, high, low, close, adj_close, volume
const std::size_t COLUMN_COUNT = 7;
const char* const WHITESPACE = " \t\r";

std::runtime_error parse_error(const std::string& file_path, std::size_t line_number, const std::string& reason){
    return std::runtime_error(file_path + ":" + std::to_string(line_number) + ": " + reason);
}

double parse_number(const std::string& text, const std::string& file_path, std::size_t line_number){
    try {
        std::size_t parsed = 0;
        const double value = std::stod(text, &parsed);
        if (text.find_first_not_of(WHITESPACE, parsed) == std::string::npos) {
            return value;
        }
    }
    catch (const std::logic_error&) {
        // std::stod reports bad input as invalid_argument / out_of_range;
        // both are rethrown below with the position in the file.
    }
    throw parse_error(file_path, line_number, "invalid number '" + text + "'");
}

} // namespace

    // historical data in map format <timestamp, [open, high, low, close, adj_close, volume]>
std::map<std::string, std::tuple<double, double, double, double, double, double>> read_trading_data(std::string file_path){

    std::map<std::string, std::tuple<double, double, double, double, double, double>> innerMap;

    std::string line, lineItem;

    std::ifstream filestream(file_path);
    if(!filestream.is_open()) {
        throw std::runtime_error("Could not open file: " + file_path);
    }

    // skip the first row in the data file where always the head info
    std::getline(filestream, line);
    std::size_t line_number = 1;

    // read the raw data line by line
    while (std::getline(filestream, line)) {
        ++line_number;
        if (line.find_first_not_of(WHITESPACE) == std::string::npos) {
            continue; // blank line
        }

        std::stringstream ss(line);
        std::vector<std::string> lineVector;

        while (std::getline(ss, lineItem, ',')) {
            lineVector.emplace_back(lineItem);
        }

        if (lineVector.size() < COLUMN_COUNT) {
            throw parse_error(file_path, line_number,
                              "expected " + std::to_string(COLUMN_COUNT) + " columns, got " + std::to_string(lineVector.size()));
        }

        const auto number = [&](std::size_t column) {
            return parse_number(lineVector[column], file_path, line_number);
        };
        innerMap.insert({lineVector[0], std::make_tuple(number(1), number(2), number(3), number(4), number(5), number(6))});
    }
    return innerMap;
}

} //namespace data
} //namespace intermedia
} //namespace libminimal
