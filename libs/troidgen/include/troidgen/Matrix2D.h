#pragma once

#include <cstddef>
#include <vector>

namespace troidgen {

/// Row-major matrix. Get and Set clamp out-of-range indices to the nearest edge, as the
/// original does.
template <typename T>
class Matrix2D
{
public:
    Matrix2D(int rows, int cols, const T& def)
        : m_data(static_cast<std::size_t>(rows > 0 && cols > 0 ? rows * cols : 0), def)
        , m_rows(rows)
        , m_cols(cols)
    {
    }

    T Get(int row, int col) const
    {
        return m_data[static_cast<std::size_t>(GetPos(ClampRow(row), ClampCol(col)))];
    }

    void Set(int row, int col, const T& value)
    {
        m_data[static_cast<std::size_t>(GetPos(ClampRow(row), ClampCol(col)))] = value;
    }

    void Fill(const T& value)
    {
        for (std::size_t i = 0; i < m_data.size(); ++i)
        {
            m_data[i] = value;
        }
    }

    int GetPos(int row, int col) const
    {
        return row * m_cols + col;
    }

    int Rows() const
    {
        return m_rows;
    }

    int Cols() const
    {
        return m_cols;
    }

private:
    int ClampRow(int row) const
    {
        if (row < 0)
        {
            row = 0;
        }
        if (row >= m_rows)
        {
            row = m_rows - 1;
        }
        return row;
    }

    int ClampCol(int col) const
    {
        if (col < 0)
        {
            col = 0;
        }
        if (col >= m_cols)
        {
            col = m_cols - 1;
        }
        return col;
    }

    std::vector<T> m_data;
    int m_rows = 0;
    int m_cols = 0;
};

/// Matrix used as a symmetric one: GetUpper/SetUpper always address the cell above the diagonal.
template <typename T>
class UpperMatrix2D : public Matrix2D<T>
{
public:
    using Matrix2D<T>::Matrix2D;

    T GetUpper(int row, int col) const
    {
        return row < col ? this->Get(row, col) : this->Get(col, row);
    }

    void SetUpper(int row, int col, const T& value)
    {
        if (row < col)
        {
            this->Set(row, col, value);
        }
        else
        {
            this->Set(col, row, value);
        }
    }
};

}
