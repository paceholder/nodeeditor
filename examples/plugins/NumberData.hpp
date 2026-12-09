#pragma once

#include <QtNodes/NodeData>

/// The data type that both plugins use. A plugin that sends it and a plugin that receives it
/// must agree on this class. Here they share this header.
class NumberData : public QtNodes::NodeData
{
public:
    explicit NumberData(double value = 0.0)
        : _value(value)
    {}

    QtNodes::NodeDataType type() const override { return {"number", "Number"}; }

    double value() const { return _value; }

private:
    double _value;
};
