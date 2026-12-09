
#include <string>
#include <vector>
#include <algorithm>
#include <format>
#include <iomanip>

namespace isa
{

    const int symbol_size = 10;

    struct symbol
    {
        int value;
        int version;
    };

    class table_lookup
    {
    public:
        symbol x; 
        symbol y;
    };

    class table
    {
    public:
        symbol values[symbol_size][symbol_size];
        symbol row[symbol_size];
        symbol column[symbol_size];

        inline symbol get(table_lookup tl)
        {
            return values[tl.x.value][tl.y.value];
        }

        inline table_lookup get(symbol s)
        {
            for (int i = 0; i < symbol_size; i++) {
                for (int j = 0; j < symbol_size; j++) {
                    if (values[i][j].value == s.value && values[i][j].version == s.version) {
                        return { column[i], row[j] };
                    }
                }
            }
            return { -1, -1 };
        }

        void print()
        {
            std::cout << std::setw(5) << " ";
            for (int i = 0; i < symbol_size; i++)
            {
                std::cout << std::setw(5) << i;
            }
            std::cout << std::endl;
            for (int i = 0; i < symbol_size; i++)
            {
                std::cout << std::setw(5) << i;
                for (int j = 0; j < symbol_size; j++)
                {
                    std::string text = std::format("{}#{}", values[i][j].value, values[i][j].version);

                    std::cout << std::setw(5) << text;
                }
                std::cout << std::endl;
            }
        }
    };

    class add_table : public table
    {
    public:
        add_table(std::vector<symbol>& _versions)
        {
            for (int i = 0; i < symbol_size; i++)
            {
                for (int j = 0; j < symbol_size; j++)
                {
                    int c = (i + j) % symbol_size;
                    int v = _versions[c].value;
                    symbol x;
                    x.value = c;
                    x.version = v;
                    _versions[c].value++;
                    this->values[i][j] = x;
                }
            }
        }
    };

    class carry_table : public table
    {
    public:
        carry_table(std::vector<symbol>& _versions)
        {
            for (int i = 0; i < symbol_size; i++)
            {
                for (int j = 0; j < symbol_size; j++)
                {
                    int c = (i + j) / symbol_size;
                    int v = _versions[c].value;
                    symbol x;
                    x.value = c;
                    x.version = v;
                    _versions[c].value++;
                    values[i][j] = x;
                }
            }
        }
    };

    enum register_name
    {
        A = 'A',
        X = 'X',
        Y = 'Y',
        C = 'C',
        R = 'R',
        T = 'T',
        B = 'B',
        U = 'U'
    };

    class register_id
    {
    public:
        register_name name;
        int index;

        register_id(register_name _name, int _index)
        {
            name = _name;
            index = _index;
        }

        register_id(register_name _name)
        {
            name = _name;
            index = 0;
        }

        register_id() : name(register_name::U), index(0)
        {

        }
    };

    enum op_code
    {
        load_register = 1,
        load_immediate = 2,
        load_add = 3,
        load_carry = 4,
        load_nop = 5
    };

    class register_reference
    {
    public: 
        register_id name;
        symbol*     data;

        register_reference(register_id _name) : name(_name), data(nullptr)
        {
            ;
        }
        register_reference() : name(register_name::U), data(nullptr)
        {
            ;
        }
    };

    class operand
    {
    public:
        register_reference                  register_source;
        symbol                              immediate_source;
        register_reference                  lookup_column;
        register_reference                  lookup_row;
        std::shared_ptr<table>              lookup_table;
    };

    class instruction
    {
    public:
        op_code               type;
        register_reference    destination;
        operand               source;
        symbol                value;
    };

    class addition_calculator 
    {
    public:

        std::vector<symbol> versions;
        std::vector<add_table> add_tables;
        std::vector<carry_table> carry_tables;

        addition_calculator(int _column_count) 
        {
            column_count = _column_count;

            T.resize(column_count+1);
            B.resize(column_count+1);
            R.resize(column_count+1);

            int carry_size = column_count * (column_count + 1);
            C.resize(carry_size);

            T_used.resize(column_count + 1);
            B_used.resize(column_count + 1);
            R_used.resize(column_count + 1);
            C_used.resize(carry_size);

            // initialize the add table and carry table
            int carry_start = 0;
            int carry_needed = 0;

            for (int column_idx = 0; column_idx < column_count; column_idx++)
            {
                int new_carry_needed = carry_needed;
                if (carry_needed > carry_start) {
                    load_register(register_name::A, 0, register_name::C, carry_start);
                    carry_start++;
                    while (carry_needed > carry_start) {
                        load_register(register_name::X, 0, register_name::C, carry_start);
                        load_carry(register_name::C, new_carry_needed, register_name::A, register_name::X );
                        load_add(register_name::A, 0, register_name::A, register_name::X);
                        carry_start++;
                        new_carry_needed++;
                    }
                    load_register(register_name::X, 0, register_name::T, column_idx);
                    load_carry(register_name::C, new_carry_needed, register_name::A, register_name::X);
                    load_add(register_name::A, 0, register_name::A, register_name::X);
                    new_carry_needed++;
                    load_register(register_name::X, 0, register_name::B, column_idx);
                    load_carry(register_name::C, new_carry_needed, register_name::A, register_name::X);
                    load_add(register_name::A, 0, register_name::A, register_name::X);
                    new_carry_needed++;
                    load_register(register_name::R, column_idx, register_name::A, 0);
                }
                else {
                    load_register(register_name::A, 0, register_name::T, column_idx);
                    load_register(register_name::X, 0, register_name::B, column_idx);
                    load_carry(register_name::C, new_carry_needed, register_name::A, register_name::X);
                    load_add(register_name::A, 0, register_name::A, register_name::X);
                    new_carry_needed++;
                    load_register(register_name::R, column_idx, register_name::A, 0);
                }
                carry_needed = new_carry_needed;
            }

            if (carry_needed > carry_start) {
                load_register(register_name::A, 0, register_name::C, carry_start);
                carry_start++;
                while (carry_needed > carry_start) {
                    load_register(register_name::X, 0, register_name::C, carry_start);
                    load_add(register_name::A, 0, register_name::A, register_name::X);
                    carry_start++;
                }
                load_register(register_name::R, column_count, register_name::A, 0);
            }
        }

        std::string top, bottom;
        int column_count;

        std::vector<symbol> T;
        std::vector<symbol> B;

        symbol A, X, Y;
        std::vector<symbol> C;
        std::vector<symbol> R;

        // for the solver
        bool A_used, X_used, Y_used;
        std::vector<char> T_used;
        std::vector<char> B_used;
        std::vector<char> C_used;
        std::vector<char> R_used;

        add_table add;
        carry_table carry;

        std::vector<instruction> instructions;

        bool trace = true;

        void run(int _top, int _bottom)
        {
            std::string top_str = std::to_string(_top);
            std::string bottom_str = std::to_string(_bottom);
            run(top_str, bottom_str);
        }

        void run(std::string _top, std::string _bottom)
        {
            top = _top;
            bottom = _bottom;

            int lt = top.length();
            int lb = bottom.length();

            if (trace) 
            {
                std::cout << "add: " << std::endl;
                add.print();
                std::cout << "carry: " << std::endl;
                carry.print();
            }

            if (std::max(lb, lt) >= column_count) {
                std::cout << "Error: input too long" << std::endl;
                return;
            }

            for (int c = 0; c < C.size(); c++)
            {
                C[c] = { 0, 0 };
            }

            for (int c = 0; c < T.size(); c++)
            {
                T[c] = { 0, 0 };
            }

            for (int c = 0; c < B.size(); c++)
            {
                B[c] = { 0, 0 };
            }

            for (int c = 0; c < R.size(); c++)
            {
                R[c] = { 0, 0 };
            }

            for (int k = 0, i = lt - 1; i >= 0; i--, k++)
            {
                T[k] = { top[i] - '0' , 0 };
            }

            for (int k = 0, i = lb - 1; i >= 0; i--, k++)
            {
                B[k] = { bottom[i] - '0', 0 };
            }

            for (int k = 0; k < column_count; k++)
            {
                if (k >= T.size())
                {
                    T[k] = { 0, 0 };
                }
                if (k >= B.size())
                {
                    B[k] = { 0, 0 };
                }
                R[k] = { 0, 0 };
            }

            if (trace) {
                std::cout << top << "+" << bottom << std::endl;
            }
            for (auto &instr : instructions)
            {
                switch (instr.type) {
                case op_code::load_register:
                    run_load_register(instr);
                    break;
                case op_code::load_immediate:
                    run_load_immediate(instr);
                    break;
                case op_code::load_add:
                    run_load_add(instr);
                    break;
                case op_code::load_carry:
                    run_load_carry(instr);
                    break;
                case op_code::load_nop:
                    break;
                }
            }

            std::string result;
            std::string decorated_result;

            for (int i = R.size() - 1; i >= 0; i--)
            {
                char s = (char)R[i].value + '0';
                result += s;
                decorated_result += std::format("{}#{}", R[i].value, R[i].version) + " ";
            }

            std::cout << result << " <= " << decorated_result << " = " << _top << " + " << _bottom << std::endl;
        }

        void solve(std::string _result)
        {
            int rt = _result.length();

            if (trace)
            {
                std::cout << "add: " << std::endl;
                add.print();
                std::cout << "carry: " << std::endl;
                carry.print();
            }

            if (rt >= column_count) {
                std::cout << "Error: input too long" << std::endl;
                return;
            }

            for (int c = 0; c < C.size(); c++)
            {
                C[c] = { 0, 0 };
            }

            for (int c = 0; c < T.size(); c++)
            {
                T[c] = { 0, 0 };
            }

            for (int c = 0; c < B.size(); c++)
            {
                B[c] = { 0, 0 };
            }

            for (int c = 0; c < R.size(); c++)
            {
                R[c] = { 0, 0 };
            }

            for (int k = 0, i = rt - 1; i >= 0; i--, k++)
            {
                R[k] = { _result[i] - '0' , 0 };
            }

            // for the solver
            A_used, X_used, Y_used = false;
            std::fill(T_used.begin(), T_used.end(), false);
            std::fill(B_used.begin(), B_used.end(), false);
            std::fill(R_used.begin(), R_used.end(), true);
            std::fill(C_used.begin(), C_used.end(), false);

            if (trace) {
                std::cout << _result << std::endl;
            }

            for (auto iinstr = instructions.rbegin(); iinstr != std::rend(instructions); iinstr++)
            {
                auto& instr = *iinstr;
                switch (instr.type) {
                case op_code::load_register:
                    solve_load_register(instr);
                    break;
                case op_code::load_immediate:
                    solve_load_immediate(instr);
                    break;
                case op_code::load_add:
                    solve_load_add(instr);
                    break;
                case op_code::load_carry:
                    solve_load_carry(instr);
                    break;
                case op_code::load_nop:
                    break;
                }
            }

            std::string result;
            std::string decorated_result;

            for (int i = R.size() - 1; i >= 0; i--)
            {
                char s = (char)R[i].value + '0';
                result += s;
                decorated_result += std::format("{}#{}", R[i].value, R[i].version) + " ";
            }

        }


    private:

        void load_register_reference(register_reference &_src)
        {
            switch (_src.name.name) {
            case register_name::A:
                _src.data = &A;
                break;
            case register_name::X:
                _src.data = &X;
                break;
            case register_name::Y:
                _src.data = &Y;
                break;
            case register_name::R:
                _src.data = &R[_src.name.index];
                break;
            case register_name::C:
                _src.data = &C[_src.name.index];
                break;
            case register_name::T:
                _src.data = &T[_src.name.index];
                break;
            case register_name::B:
                _src.data = &B[_src.name.index];
                break;
            default:
                _src.data = nullptr;
                break;
            }
        }

        std::string get_name(register_reference& _src)
        {
            switch (_src.name.name) {
            case register_name::A:
                return std::string( "A" );
            case register_name::X:
                return std::string( "X" );
            case register_name::Y:
                return std::string( "Y" );
            case register_name::C:
                return std::format("C{}", _src.name.index );
            case register_name::R:
                return std::format("R{}", _src.name.index );
            case register_name::T:
                return std::format("T{}", _src.name.index);
            case register_name::B:
                return std::format("B{}", _src.name.index);
            default:
                return std::string("Unknown");
            }
        }

        std::string get_name(symbol s)
        {
            return std::format("{}#{}", s.value, s.version);
        }
       
        bool mark_register(register_reference& _dest, symbol _src)
        {
            switch (_dest.name.name) {
            case register_name::C:
                if (C_used[_dest.name.index] && C[_dest.name.index].value != _src.value) {
                    std::cout << "Conflict detected: " << get_name(_dest) << " != " << get_name(_src) << std::endl;
                    return true;
                }
                else if (!C_used[_dest.name.index]) {
                    C_used[_dest.name.index] = true;
                }
                return false;
            case register_name::R:
                if (R_used[_dest.name.index] && R[_dest.name.index].value != _src.value) {
                    std::cout << "Conflict detected: " << get_name(_dest) << " != " << get_name(_src) << std::endl;
                    return true;
                }
                else if (!R_used[_dest.name.index]) {
                    R_used[_dest.name.index] = true;
                }
                return false;
            case register_name::T:
                if (T_used[_dest.name.index] && T[_dest.name.index].value != _src.value) {
                    std::cout << "Conflict detected: " << get_name(_dest) << " != " << get_name(_src) << std::endl;
                    return true;
                }
                else if (!T_used[_dest.name.index]) {
                    T_used[_dest.name.index] = true;
                }
                return false;
            case register_name::B:
                if (B_used[_dest.name.index] && B[_dest.name.index].value != _src.value) {
                    std::cout << "Conflict detected: " << get_name(_dest) << " != " << get_name(_src) << std::endl;
                    return true;
                }
                else if (!B_used[_dest.name.index]) {
                    B_used[_dest.name.index] = true;
                }
                return false;
            default:
                return false;
            }
        }

        void load_immediate(register_name _dest_register_name, int _dest_index, symbol value)
        {
            instruction mov;
            mov.destination = register_id( _dest_register_name, _dest_index );
            load_register_reference(mov.destination);
            mov.source.immediate_source = value;
            mov.type = op_code::load_immediate;
            instructions.push_back(mov);
        }

        void run_load_immediate(instruction& mov)
        {
            *mov.destination.data = mov.source.immediate_source;
            if (trace) {
                std::cout << "load_immediate " << get_name(mov.destination) << " = " << get_name(mov.source.immediate_source) << std::endl;
            }
        }

        bool solve_load_immediate(instruction& mov)
        {
            if (mov.destination.data->value != mov.source.immediate_source.value || mov.destination.data->value != mov.source.immediate_source.version) {
                std::cout << "Conflict detected: " << get_name(mov.destination) << " != " << get_name(mov.source.immediate_source) << std::endl;
                return false;
            }
            if (trace) {
                std::cout << "load_immediate " << get_name(mov.destination) << " = " << get_name(mov.source.immediate_source) << std::endl;
            }
            return false;
        }

        void load_register(register_name _dest_register_name, int _dest_index, register_name _src_register_name, int _src_index)
        {
            instruction mov;
            mov.destination = register_id( _dest_register_name, _dest_index );
            load_register_reference(mov.destination);
            mov.source.register_source = register_id( _src_register_name, _src_index );
            load_register_reference(mov.source.register_source);
            mov.type = op_code::load_register;
            instructions.push_back(mov);
        }

        void run_load_register(instruction& mov)
        {
            *mov.destination.data = *mov.source.register_source.data;
            if (trace) {
                std::cout << "load_register " << get_name(mov.destination) << " = " << get_name(mov.source.register_source) << " " << get_name(*mov.source.register_source.data) << std::endl;
            }
        }

        bool solve_load_register(instruction& mov)
        {
            if (mark_register(mov.source.register_source, *mov.destination.data)) {
                return true;
            }
            *mov.source.register_source.data = *mov.destination.data;
            if (trace) {
                std::cout << "load_register " << get_name(mov.destination) << " = " << get_name(mov.source.register_source) << " " << get_name(*mov.source.register_source.data) << std::endl;
            }
            return false;
        }

        void load_add(register_name _dest_register_name, int _dest_index, register_name _src_register_row, register_name _src_register_column)
        {
            instruction ldadd;
            ldadd.destination = register_id( _dest_register_name, _dest_index );
            load_register_reference(ldadd.destination);
            ldadd.source.lookup_table = &add;
            ldadd.source.lookup_row = register_id( _src_register_row, 0 );
            load_register_reference(ldadd.source.lookup_row);
            ldadd.source.lookup_column = register_id( _src_register_column, 0 );
            load_register_reference(ldadd.source.lookup_column);
            ldadd.type = op_code::load_add;
            instructions.push_back(ldadd);
        }

        void run_load_add(instruction& mov)
        {
            table_lookup tl;
            tl.y = mov.source.lookup_row.data->value;
            tl.x = mov.source.lookup_column.data->value;
            *mov.destination.data = mov.source.lookup_table->get(tl);
            if (trace) {
                std::cout << "load_add " << get_name(mov.destination) << " = " << tl.x << "+" << tl.y << " <= " << get_name(mov.source.lookup_row) << " x " << get_name(mov.source.lookup_column) << " " << get_name(*mov.destination.data) << std::endl;
            }
        }

        bool solve_load_add(instruction& mov)
        {
            // there is a problem in the reverse table lookups.
            table_lookup tl = mov.source.lookup_table->get(*mov.destination.data);

            mov.source.lookup_row.data->value = tl.y;
            mov.source.lookup_column.data->value = tl.x;

            if (trace) {
                std::cout << "solve_add " << get_name(mov.destination) << " = " << tl.x << "+" << tl.y << " <= " << get_name(mov.source.lookup_row) << " x " << get_name(mov.source.lookup_column) << " " << get_name(*mov.destination.data) << std::endl;
            }
        }

        void load_carry(register_name _dest_register_name, int _dest_index, register_name _src_register_row, register_name _src_register_column)
        {
            instruction ldcarry;
            ldcarry.destination = register_id(_dest_register_name, _dest_index);
            load_register_reference(ldcarry.destination);
            ldcarry.source.lookup_table = &carry;
            ldcarry.source.lookup_row = register_id(_src_register_row, 0);
            load_register_reference(ldcarry.source.lookup_row);
            ldcarry.source.lookup_column = register_id(_src_register_column, 0);
            load_register_reference(ldcarry.source.lookup_column);
            ldcarry.type = op_code::load_carry;
            instructions.push_back(ldcarry);
        }
       

        void run_load_carry(instruction& mov)
        {
            table_lookup tl;
            tl.y = mov.source.lookup_row.data->value;
            tl.x = mov.source.lookup_column.data->value;
            *mov.destination.data = mov.source.lookup_table->get(tl);
            if (trace) {
                std::cout << "load_carry " << get_name(mov.destination) << " = " << tl.x << "c" << tl.y << " <= " << get_name(mov.source.lookup_row) << " x " << get_name(mov.source.lookup_column) << " " << get_name(*mov.destination.data) << std::endl;
            }
        }

        bool solve_load_carry(instruction& mov)
        {
            table_lookup tl = mov.source.lookup_table->get(*mov.destination.data);

            mov.source.lookup_row.data->value = tl.y;
            mov.source.lookup_column.data->value = tl.x;

            if (trace) {
                std::cout << "solve_load_carry " << get_name(mov.destination) << " = " << tl.x << "c" << tl.y << " <= " << get_name(mov.source.lookup_row) << " x " << get_name(mov.source.lookup_column) << " " << get_name(*mov.destination.data) << std::endl;
            }
        }
    };
}
