#pragma once
#include <QWidget>
#include <QLabel>
#include <QMovie>
#include <QTimer>

class CatWindow : public QWidget {
    Q_OBJECT
public:
    explicit CatWindow(QWidget* parent = nullptr);
    void showCat();

protected:
    void mousePressEvent(QMouseEvent* event) override;

private slots:
    void onFrameChanged(int frameNumber);

private:
    QLabel* m_label          = nullptr;
    QMovie* m_movie          = nullptr;
    QTimer* m_autoHideTimer  = nullptr;
    bool    m_useCuda        = false;
};
