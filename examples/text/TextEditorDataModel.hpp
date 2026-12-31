#pragma once

#include <QtCore/QObject>
#include <QtCore/QPointer>

#include "TextData.hpp"

#include <QtNodes/NodeDelegateModel>

using QtNodes::NodeData;
using QtNodes::NodeDelegateModel;
using QtNodes::PortIndex;
using QtNodes::PortType;

class QPlainTextEdit;

class TextEditorDataModel : public NodeDelegateModel
{
    Q_OBJECT

public:
    TextEditorDataModel();

    ~TextEditorDataModel() override;

public:
    QString caption() const override { return QString("Text Editor"); }

    bool captionVisible() const override { return false; }

    static QString Name() { return QString("TextEditorDataModel"); }

    QString name() const override { return TextEditorDataModel::Name(); }

public:
    unsigned int nPorts(PortType portType) const override;

    NodeDataType dataType(PortType portType, PortIndex portIndex) const override;

    std::shared_ptr<NodeData> outData(PortIndex const portIndex) override;

    void setInData(std::shared_ptr<NodeData>, PortIndex const) override {}

    QWidget *embeddedWidget() override;

private Q_SLOTS:

    void onTextEdited();

private:
    QPointer<QPlainTextEdit> _plainTextEdit;
};
