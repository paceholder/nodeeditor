#include "NumberData.hpp"
#include "PluginInterface.hpp"

#include <QtNodes/NodeDelegateModel>

#include <QtCore/QObject>
#include <QtCore/QtPlugin>
#include <QtWidgets/QDoubleSpinBox>

using QtNodes::NodeData;
using QtNodes::NodeDataType;
using QtNodes::NodeDelegateModel;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::PortIndex;
using QtNodes::PortType;

class NumberSourceModel : public NodeDelegateModel
{
public:
    QString caption() const override { return "Number Source"; }

    QString name() const override { return "NumberSource"; }

    unsigned int nPorts(PortType type) const override { return type == PortType::Out ? 1 : 0; }

    NodeDataType dataType(PortType, PortIndex) const override { return NumberData().type(); }

    std::shared_ptr<NodeData> outData(PortIndex) override
    {
        return std::make_shared<NumberData>(_spinBox ? _spinBox->value() : 0.0);
    }

    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}

    QWidget *embeddedWidget() override
    {
        if (!_spinBox) {
            _spinBox = new QDoubleSpinBox();
            _spinBox->setRange(-1000.0, 1000.0);
            connect(_spinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this] {
                Q_EMIT dataUpdated(0);
            });
        }
        return _spinBox;
    }

private:
    QDoubleSpinBox *_spinBox = nullptr;
};

class SourcePlugin
    : public QObject
    , public PluginInterface
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "QtNodes.examples.PluginInterface/1.0")
    Q_INTERFACES(PluginInterface)

public:
    void registerModels(NodeDelegateModelRegistry &registry) override
    {
        registry.registerModel<NumberSourceModel>("Sources");
    }
};

#include "SourcePlugin.moc"
