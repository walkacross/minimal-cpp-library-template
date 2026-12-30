#pragma once

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include "libminimal/intermediate/data_container/spreadsheet/spreadsheet.h"

namespace libminimal { namespace intermediate { namespace data_container {

class Select{
public:
    virtual ~Select() = default;

    // Return true if the specified row should be selected.
    virtual bool select(const Spreadsheet* sheet, int row) const = 0;
};

// A common type of criterion for selection is to perform a comparison based on
// the contents of one column.  This class contains contains the logic needed
// for dealing with columns. Note that this class is also an abstract base
// class, derived from Select.  It introduces a new select function (taking just
// a string) and implements the original interface in terms of this.  Derived
// classes need only implement the new select function.  You may choose to
// derive from Select or Select_Column at your convenience.
class Select_Column: public Select{
protected:
    int column;
public:
    Select_Column(const Spreadsheet* sheet, const std::string& name){
        column = sheet->get_column_by_name(name);
    }

    bool select(const Spreadsheet* sheet, int row) const override{
        return select(sheet->cell_data(row, column));
    }

    // Derived classes can instead implement this simpler interface.
    virtual bool select(const std::string& s) const = 0;
};


class Select_Contains : public Select_Column{
protected:
    std::string str;
public:
    // Keep select(sheet, row) visible next to the overload implemented here.
    using Select_Column::select;

    Select_Contains(const Spreadsheet* sheet, const std::string& colNam, const std::string& sstr) : Select_Column(sheet, colNam) {
        str = sstr;
    }

    bool select(const std::string& s) const override {
        return s.find(str) != std::string::npos;
    }
};

// The combinators below share their operands through std::shared_ptr, so an
// operand can be reused elsewhere and nobody has to delete it by hand.
class Select_Not: public Select {
protected:
    std::shared_ptr<Select> con;
public:
    explicit Select_Not(std::shared_ptr<Select> var) : con(std::move(var)) {
        if (!con) {
            throw std::invalid_argument("Select_Not: operand must not be null");
        }
    }

    bool select(const Spreadsheet* sheet, int row) const override {
        return !con->select(sheet, row);
    }
};

class Select_And : public Select {
protected:
    std::shared_ptr<Select> and1;
    std::shared_ptr<Select> and2;

public:
    Select_And(std::shared_ptr<Select> var1, std::shared_ptr<Select> var2)
        : and1(std::move(var1)), and2(std::move(var2)) {
        if (!and1 || !and2) {
            throw std::invalid_argument("Select_And: operands must not be null");
        }
    }

    bool select(const Spreadsheet* sheet, int row) const override {
        return and1->select(sheet, row) && and2->select(sheet, row);
    }
};

class Select_Or : public Select {
protected:
    std::shared_ptr<Select> or1;
    std::shared_ptr<Select> or2;

public:
    Select_Or(std::shared_ptr<Select> var1, std::shared_ptr<Select> var2)
        : or1(std::move(var1)), or2(std::move(var2)) {
        if (!or1 || !or2) {
            throw std::invalid_argument("Select_Or: operands must not be null");
        }
    }

    bool select(const Spreadsheet* sheet, int row) const override {
        return or1->select(sheet, row) || or2->select(sheet, row);
    }
};

} // namespace data_container
} // namespace intermediate
} // namespace libminimal
