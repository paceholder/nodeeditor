#include "TextEditorDataModel.hpp"

#include <QtWidgets/QPlainTextEdit>

TextEditorDataModel::TextEditorDataModel()
    : _plainTextEdit{nullptr}
{
    //
}

TextEditorDataModel::~TextEditorDataModel()
{
    delete _plainTextEdit;
}

unsigned int TextEditorDataModel::nPorts(PortType portType) const
{
    unsigned int result = 1;

    switch (portType) {
    case PortType::In:
        result = 0;
        break;

    case PortType::Out:
        result = 1;

    default:
        break;
    }

    return result;
}

void TextEditorDataModel::onTextEdited()
{
    Q_EMIT dataUpdated(0);
}

NodeDataType TextEditorDataModel::dataType(PortType, PortIndex) const
{
    return TextData().type();
}

std::shared_ptr<NodeData> TextEditorDataModel::outData(PortIndex const portIndex)
{
    Q_UNUSED(portIndex);
    return std::make_shared<TextData>(_plainTextEdit->toPlainText());
}

QWidget *TextEditorDataModel::embeddedWidget()
{
    if (!_plainTextEdit) {

        QString defaultText{};
        for (int i = 0; i < 20; ++i) {
            defaultText += "This is sample text line " + QString::number(i + 1) + "\n";
        }

        _plainTextEdit = new QPlainTextEdit(defaultText);

        connect(_plainTextEdit,
                &QPlainTextEdit::textChanged,
                this,
                &TextEditorDataModel::onTextEdited);
    }

    return _plainTextEdit;
}
