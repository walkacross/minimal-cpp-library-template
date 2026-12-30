#pragma once

// this is from https://github.com/ShaikeMukul/cs100_lab06
#include <string>
#include <initializer_list>
#include <memory>
#include <vector>
#include <iosfwd>

namespace libminimal { namespace intermediate { namespace data_container {

class Select;

class Spreadsheet{

    std::vector<std::string> column_names;
    std::vector<std::vector<std::string> > data;
    std::shared_ptr<Select> select;

public:
    const std::string& cell_data(int row, int column) const{
        return data.at(row).at(column);
    }

    std::string& cell_data(int row, int column){
        return data.at(row).at(column);
    }

    // The selection is shared, not owned exclusively: the same Select may be
    // used by several spreadsheets. Pass nullptr to select every row again.
    void set_selection(std::shared_ptr<Select> new_select);

    void print_selection(std::ostream& out) const;

    void clear();
    void set_column_names(const std::vector<std::string>& names);
    void add_row(const std::vector<std::string>& row_data);
    int get_column_by_name(const std::string& name) const;
};

} // namespace data_container
} // namespace intermediate
} // namespace libminimal
