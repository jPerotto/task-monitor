#ifndef _TASK_MONITOR_H
#define _TASK_MONITOR_H

/**
 * @file task-monitor.h
 * @author Juliano Perotto (julianoperotto@gmail.com)
 * @brief CLASSE PARA MONITORAMENTO DINAMICO DE TASK PARA USO DE CPU
 * @version 1.0.0
 * @date 2025-07-08
 * @copyright Copyright (c) 2025 \c jPerotto
 */

/**
 * @brief INCLUDES DE OPERACAO
 */
#include <Arduino.h>     ///< BIBLIOTECA PRINCIPAL DO ARDUINO
#include <debug-board.h> ///< BIBLIOTECA PARA CONTROLE DE ENVIO DOS LOGS
#include <vector>        ///< CLASSE DE CONTROLE DE VETOR DO C++

/**
 * @def TIME_DEFAULT_PRINT
 * @brief Default CPU print time.
 */
#define TIME_DEFAULT_PRINT 5000

/**
 * @def TOTAL_CPU_NUM
 * @brief Number of CPUs for the ESP32.
 */
#define TOTAL_CPU_NUM 2

/**
 * @def OFFSET_VECTOR
 * @brief Vector position offset.
 */
#define OFFSET_VECTOR 1

/**
 * @struct taskData_t
 * @brief Structure for task monitoring.
 */
typedef struct
{
    String name;                        ///< Name of the task.
    uint64_t activeTime[TOTAL_CPU_NUM]; ///< Operation time each time the task is active.
    uint64_t lastStart[TOTAL_CPU_NUM];  ///< Total task operation time.
    double totalPct[TOTAL_CPU_NUM];     ///< Average CPU usage percentage per task.
} taskData_t;

/**
 * @brief MONITORAMENTO DO USO DE CPU POR TASKS
 * @author jPerotto
 */
class taskMonitor
{
public:
    taskMonitor(uint32_t timePrintCPU = TIME_DEFAULT_PRINT);

    uint8_t add(const String &taskName);
    void loop(uint8_t taskId);
    void end(uint8_t taskId);
    void printCPU(void);
    void reset(void);

private:
    std::vector<taskData_t> _tasks;      ///< VETOR PARA MONITORAMENTO DAS TASK
    uint32_t _timePrintCPU;              ///< TEMPO PARA CONTROLE DE IMPRESSAO
    uint32_t _lastPrint;                 ///< CONTROLE DE IMPRESSAO DE MONITORAMENTO
    uint64_t _lastPrintTime;             ///< ULTIMA VEZ QUE IMPRIMIU O USO DE CPU
    uint32_t _idleSampleCount;           ///< MONITORAMENTO DE TEMPO OCIOSO
    double _idleTotalPct[TOTAL_CPU_NUM]; ///< TEMPO OCIOSO TOTAL POR CPU
};

#endif
