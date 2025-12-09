#include "task-monitor.h"

/**
 * @brief Construtor da classe taskMonitor.
 *
 * Inicializa o monitor de tarefas com um intervalo de impressao configurado.
 * Configura contadores internos e define o estado inicial para rastreamento de uso de CPU.
 *
 * @param timePrintCPU Intervalo em milissegundos para impressao das estatisticas de CPU.
 *                     Padrao: TIME_DEFAULT_PRINT.
 */
taskMonitor::taskMonitor(uint32_t timePrintCPU)
{
    _lastPrintTime = micros();
    _idleTotalPct[PRO_CPU_NUM] = 0.0;
    _idleTotalPct[APP_CPU_NUM] = 0.0;
    _idleSampleCount = 0;
    _lastPrint = 0;
    _timePrintCPU = timePrintCPU;
}

/**
 * @brief Adiciona uma nova tarefa ao monitor.
 *
 * Cria uma estrutura taskData_t com valores iniciais e a armazena no vetor interno.
 *
 * @param taskName Nome descritivo da tarefa.
 * @return Identificador da tarefa (indice no vetor menos OFFSET_VECTOR).
 */
uint8_t taskMonitor::add(const String &taskName)
{
    taskData_t task;
    task.name = taskName;
    task.activeTime[PRO_CPU_NUM] = 0;
    task.activeTime[APP_CPU_NUM] = 0;
    task.lastStart[PRO_CPU_NUM] = 0;
    task.lastStart[APP_CPU_NUM] = 0;
    task.totalPct[PRO_CPU_NUM] = 0.0;
    task.totalPct[APP_CPU_NUM] = 0.0;
    _tasks.push_back(task);

    return _tasks.size() - OFFSET_VECTOR;
}

/**
 * @brief Inicia a medicao de tempo ativo de uma tarefa.
 *
 * Registra o timestamp atual em micros() para a tarefa e core especificados.
 * Se taskId for invalido, a chamada e ignorada.
 *
 * @param taskId Identificador da tarefa a ser iniciada.
 */
void taskMonitor::loop(uint8_t taskId)
{
    if (taskId >= _tasks.size())
        return;

    uint32_t coreId = xPortGetCoreID();
    _tasks[taskId].lastStart[coreId] = micros();
}

/**
 * @brief Encerra a medicao de tempo ativo de uma tarefa.
 *
 * Calcula o tempo decorrido desde o ultimo loop() e acumula em activeTime.
 * Se taskId for invalido, a chamada e ignorada.
 *
 * @param taskId Identificador da tarefa a ser encerrada.
 */
void taskMonitor::end(uint8_t taskId)
{
    if (taskId >= _tasks.size())
        return;

    uint32_t coreId = xPortGetCoreID();
    uint64_t now = micros();
    _tasks[taskId].activeTime[coreId] += (now - _tasks[taskId].lastStart[coreId]);
}

/**
 * @brief Calcula e registra o uso de CPU por tarefa.
 *
 * Verifica se o intervalo de impressao foi atingido, entao calcula a porcentagem
 * de uso de CPU para cada tarefa em cada core, escala valores para nao ultrapassar 100%,
 * atualiza medias acumuladas, registra valores atuais e medios via LOG_I,
 * calcula e registra uso ocioso (idle), e redefine contadores para o proximo ciclo.
 */
void taskMonitor::printCPU(void)
{
    uint64_t now = micros();
    uint64_t delta = now - _lastPrintTime;

    if (delta == 0)
        return;

    if ((millis() - _lastPrint) >= _timePrintCPU)
    {
        // Sum used time per core
        uint64_t used0 = 0;
        uint64_t used1 = 0;

        for (auto &t : _tasks)
        {
            used0 += t.activeTime[PRO_CPU_NUM];
            used1 += t.activeTime[APP_CPU_NUM];
        }

        float deltaF = float(delta);

        // Calculate scaling factors to cap sum at 100%
        float scale0 = used0 > delta ? (deltaF / float(used0)) : 1.0f;
        float scale1 = used1 > delta ? (deltaF / float(used1)) : 1.0f;

        LOG_I("===== USO DE CPU POR TASK (PERCENTUAL POR CORE) =====");
        for (auto &t : _tasks)
        {
            float pct0 = float(t.activeTime[PRO_CPU_NUM]) * scale0 * 100.0f / deltaF;
            float pct1 = float(t.activeTime[APP_CPU_NUM]) * scale1 * 100.0f / deltaF;
            // update running totals for average
            t.totalPct[PRO_CPU_NUM] += pct0;
            t.totalPct[APP_CPU_NUM] += pct1;
            float avg0 = t.totalPct[PRO_CPU_NUM] / (_idleSampleCount + OFFSET_VECTOR); // sampleCount = idleSampleCount+1
            float avg1 = t.totalPct[APP_CPU_NUM] / (_idleSampleCount + OFFSET_VECTOR);
            LOG_I("C0: %6.2f%% (avg %5.2f%%) | C1: %6.2f%% (avg %5.2f%%) | \t%-10s", pct0, avg0, pct1, avg1, t.name.c_str());
            // reset for next window
            t.activeTime[PRO_CPU_NUM] = 0;
            t.activeTime[APP_CPU_NUM] = 0;
        }

        // Idle time per core
        float idle0 = (deltaF * scale0 > float(used0) * scale0) ? ((deltaF * scale0 - float(used0) * scale0) * 100.0f / deltaF) : 0.0f;
        float idle1 = (deltaF * scale1 > float(used1) * scale1) ? ((deltaF * scale1 - float(used1) * scale1) * 100.0f / deltaF) : 0.0f;
        // update idle average
        _idleTotalPct[PRO_CPU_NUM] += idle0;
        _idleTotalPct[APP_CPU_NUM] += idle1;
        _idleSampleCount++;
        float idleAvg0 = _idleTotalPct[PRO_CPU_NUM] / _idleSampleCount;
        float idleAvg1 = _idleTotalPct[APP_CPU_NUM] / _idleSampleCount;
        LOG_I("C0: %6.2f%% (avg %5.2f%%) | C1: %6.2f%% (avg %5.2f%%) | \t%-10s", idle0, idleAvg0, idle1, idleAvg1, "[Idle]");

        LOG_I("======================================================");

        _lastPrintTime = now;
        _lastPrint = millis();
    }
}

/**
 * @brief Reinicia todos os dados de monitoramento para o estado inicial.
 *
 * Zera tempos ativos, timestamps e porcentoes acumuladas para todas as tarefas,
 * bem como reseta contadores de idle e redefine _lastPrintTime.
 */
void taskMonitor::reset(void)
{
    for (auto &t : _tasks)
    {
        t.activeTime[PRO_CPU_NUM] = 0;
        t.activeTime[APP_CPU_NUM] = 0;
        t.lastStart[PRO_CPU_NUM] = 0;
        t.lastStart[APP_CPU_NUM] = 0;
        t.totalPct[PRO_CPU_NUM] = 0.0;
        t.totalPct[APP_CPU_NUM] = 0.0;
    }

    _idleTotalPct[PRO_CPU_NUM] = 0.0;
    _idleTotalPct[APP_CPU_NUM] = 0.0;
    _idleSampleCount = 0;
    _lastPrintTime = micros();
}
