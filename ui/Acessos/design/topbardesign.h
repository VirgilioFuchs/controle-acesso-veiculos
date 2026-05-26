#ifndef TOPBARDESIGN_H
#define TOPBARDESIGN_H

#include <QWidget>
#include <QPushButton>

class TopBarDesign : public QWidget
{
public:
    explicit TopBarDesign(QWidget *parent = nullptr);

    QPushButton* btnVoltar() const { return m_btnVoltar; }

private:
    QPushButton *m_btnVoltar;
};

#endif // TOPBARDESIGN_H
