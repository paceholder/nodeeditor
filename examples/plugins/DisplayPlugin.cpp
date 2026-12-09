#include "NumberData.hpp"
#include "PluginInterface.hpp"

#include <QtNodes/NodeDelegateModel>

#include <QtCore/QObject>
#include <QtCore/QtPlugin>
#include <QtWidgets/QLabel>

using QtNodes::NodeData;
using QtNodes::NodeDataType;
using QtNodes::NodeDelegateModel;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::PortIndex;
using QtNodes::PortType;

class NumberDisplayModel : public NodeDelegateModel
{
public:
    QString caption() const override { return "Number Display"; }

    QString name() const override { return "NumberDisplay"; }

    unsigned int nPorts(PortType type) const override { return type == PortType::In ? 1 : 0; }

    NodeDataType dataType(PortType, PortIndex) const override { return NumberData().type(); }

    std::shared_ptr<NodeData> outData(PortIndex) override { return nullptr; }

    void setInData(std::shared_ptr<NodeData> data, PortIndex) override
    {
        // The data comes from another plugin. Check the type id and use a static cast. A
        // dynamic_cast across shared libraries depends on how each one was built.
        QString text;
        if (data && data->type().id == NumberData().type().id) {
            text = QString::number(std::static_pointer_cast<NumberData>(data)->value());
        }
        embeddedWidget();
        _label->setText(text);
    }

    QWidget *embeddedWidget() override
    {
        if (!_label) {
            _label = new QLabel();
            _label->setMinimumWidth(60);
        }
        return _label;
    }

private:
    QLabel *_label = nullptr;
};

class DisplayPlugin
    : public QObject
    , public PluginInterface
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "QtNodes.examples.PluginInterface/1.0")
    Q_INTERFACES(PluginInterface)

public:
    void registerModels(NodeDelegateModelRegistry &registry) override
    {
        registry.registerModel<NumberDisplayModel>("Displays");
    }
};

#include "DisplayPlugin.moc"
