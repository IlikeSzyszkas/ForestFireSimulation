#include "ResultsWidget.h"
#include "ui_ResultsWidget.h"

#include "SimulationView.h"
#include "DataInputWidget.h"
#include "DataStructures.h"

#include <QStackedWidget>
#include <QVBoxLayout>
#include <QPixmap>
#include <QPainter>
#include <QLabel>
#include <QLayout>
#include <QDebug>

/* ============================================================
 *  Konstruktor / destruktor
 * ============================================================ */
ResultsWidget::ResultsWidget(
    SimulationView* view,
    DataInputWidget* dataInput,
    QWidget* parent
    )
    : QWidget(parent),
    ui(new Ui::ResultsWidget),
    m_simulationView(view),
    m_dataInputWidget(dataInput)
{
    ui->setupUi(this);

    // Upewniamy się, że ramka mapy ma layout
    if (!ui->mapFrame->layout()) {
        auto* layout = new QVBoxLayout(ui->mapFrame);
        layout->setContentsMargins(0, 0, 0, 0);
    }
}

ResultsWidget::~ResultsWidget()
{
    delete ui;
    // view i dataInput są zarządzane przez MainWindow
}

/* ============================================================
 *  Renderowanie końcowej mapy
 * ============================================================ */
void ResultsWidget::displayFinalMap()
{
    if (!m_simulationView || !m_simulationView->scene())
        return;

    QRectF sceneRect = m_simulationView->scene()->sceneRect();

    QPixmap pixmap(sceneRect.size().toSize());
    pixmap.fill(Qt::white);

    QPainter painter(&pixmap);
    m_simulationView->scene()->render(&painter, QRectF(), sceneRect);
    painter.end();

    QLabel* mapLabel = new QLabel(ui->mapFrame);
    mapLabel->setAlignment(Qt::AlignCenter);

    ui->mapFrame->setFixedSize(sceneRect.size().toSize());
    mapLabel->setPixmap(
        pixmap.scaled(
            ui->mapFrame->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            )
        );

    ui->mapFrame->layout()->addWidget(mapLabel);
}

/* ============================================================
 *  Wyświetlanie wyników
 * ============================================================ */
void ResultsWidget::displayResults(
    double burnedAreaHa,
    double burnedPercent,
    int durationMin,
    double avgIntensity,
    int mapSize
    )
{
    // Usunięcie starej mapy
    QLayoutItem* item;
    while ((item = ui->mapFrame->layout()->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }

    // Aktualizacja etykiet
    ui->areaLabel->setText(
        QString::number(burnedAreaHa, 'f', 2) + " ha"
        );
    ui->percentLabel->setText(
        QString::number(burnedPercent, 'f', 2) + " %"
        );
    ui->durationLabel->setText(
        QString::number(durationMin) + " minut"
        );
    ui->intensityLabel->setText(
        QString::number(avgIntensity, 'f', 2) + " ha/min"
        );

    // Wyświetlenie końcowego stanu mapy
    displayFinalMap();

    // Debug (opcjonalne)
    qDebug() << "\n--- WYNIKI SYMULACJI ---";
    qDebug() << "Spalona powierzchnia:" << burnedAreaHa << "ha";
    qDebug() << "Procent spalonego terenu:" << burnedPercent << "%";
    qDebug() << "Czas trwania:" << durationMin << "min";
    qDebug() << "Średnia intensywność:" << avgIntensity << "ha/min";
    qDebug() << "Rozmiar mapy:" << mapSize << "x" << mapSize;
}

/* ============================================================
 *  Nowa symulacja
 * ============================================================ */
void ResultsWidget::on_newSimulationButton_clicked()
{
    if (auto* stack = qobject_cast<QStackedWidget*>(parentWidget())) {
        stack->setCurrentIndex(0);
    }
}
