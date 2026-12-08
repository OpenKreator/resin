#include <QtNodes/NodeData>

class NumberData : public QtNodes::NodeData
{
public:
    NumberData(double value = 0.0) : _value(value) {}

    // Unique type identifier
    QtNodes::NodeDataType type() const override {
        return {"number", "Number"};
    }

    double value() const { return _value; }

private:
    double _value;
};