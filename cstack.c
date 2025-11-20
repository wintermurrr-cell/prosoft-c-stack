#include "cstack.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

struct node
{
    struct node* prev; // Указатель на предыдущий элемент стека
    unsigned int size; // Размер данных в текущей ноде
    const void* data;  // Сами данные
};

typedef struct node* stack_t;

struct stack_entry
{
    int isExist;   // Существует ли сейчас стек в этой ячейке
    stack_t stack; // Верхушка стека
};

typedef struct stack_entry stack_entry_t;

struct stack_entries_table
{
    unsigned int size;      // Количество выделенных стеков
    stack_entry_t* entries; // Точка входа в стек
};

// Динамическая таблица существующих стеков
struct stack_entries_table g_table = { 0u, NULL };

hstack_t stack_new(void)
{
    // Если таблица не существует, то создаем её
    if (g_table.entries == NULL)
        g_table.entries = (stack_entry_t*)malloc(sizeof(stack_entry_t));

    // Проверяем, нет ли в таблице ранее удаленных стеков
    for (unsigned int i = 0; i < g_table.size; ++i)
    {
        // Проверяем, есть ли в текущей ячейке созданный стек
        if (g_table.entries[i].isExist)
            continue;

        // Если нашли очищенный стек, то сообщаем о его заполнении
        g_table.entries[i].isExist = 1;
        return i; // И возвращаем на него хэндлер
    }

    // Создаем новую ячейку в таблице
    g_table.entries = (stack_entry_t*)realloc(g_table.entries, (sizeof(stack_entry_t)) * (++g_table.size));

    // Создаем хэндлер нового стека
    hstack_t handler = g_table.size - 1;

    // Инициализируем стек и сообщаем о его создании
    g_table.entries[handler].stack = NULL;
    g_table.entries[handler].isExist = 1;

    // Выводим хэндлер созданного стека
    return handler;
}

void stack_free(const hstack_t hstack)
{
    if (stack_valid_handler(hstack))
        return;

    stack_t top = g_table.entries[hstack].stack; // Указатель на текущий элемент стека
    stack_t prevEl = NULL;                       // Указатель на предыдущий элемент стека

    // Цикл очистки элементов стека и их данных
    while (top != NULL)
    {
        prevEl = top->prev; // Получаем предыдущий элемент стека, если таковой существует

        free((void*)top->data); // Очищаем данные ноды стека, перед этим снимая константность
        free(top);              // Очищаем ноду

        top = prevEl; // Подставляем данные предыдущего элемента стека
    }

    // Сообщаем, что стек более не существует
    g_table.entries[hstack].isExist = 0;
    g_table.entries[hstack].stack = NULL;
}

int stack_valid_handler(const hstack_t hstack)
{
    // Проверка на положительность хэндлера (он не может быть отрицательным)
    if (hstack < 0)
        return 1;

    // Проверка на существование таблицы со стеками
    if (g_table.entries == NULL)
        return 1;

    // Проверка на то, что хэндлер не вышел за пределы массива стеков
    if (hstack >= (int)g_table.size)
        return 1;

    // Проверка на существование стека в переданном хэндлере
    if (!g_table.entries[hstack].isExist)
        return 1;

    return 0;
}

unsigned int stack_size(const hstack_t hstack)
{
    if (stack_valid_handler(hstack))
        return 0;

    unsigned int countStackElement = 0; // Счетчик элементов стека

    stack_t el = g_table.entries[hstack].stack; // Указатель на верхушку стека
    while (el != NULL)
    {
        ++countStackElement;
        el = el->prev; // Перемещаемся на элемент ниже
    }

    // Выводим размер стека
    return countStackElement;
}

void stack_push(const hstack_t hstack, const void* data_in, const unsigned int size)
{
    if (stack_valid_handler(hstack))
        return;

    // Проверяем на корректность полученных данных
    if (data_in == NULL || size == 0)
        return;

    // Выделяем память для нового указателя ноды
    stack_t newNode = (stack_t)malloc(sizeof(struct node));

    // Выделяем память для данных и копируем их
    void* data_copy = malloc(size);
    memcpy(data_copy, data_in, size);

    newNode->data = data_copy;                     // Помещаем данные в стек
    newNode->size = size;                          // Указываем размер данных в ноде
    newNode->prev = g_table.entries[hstack].stack; // Помещаем прошлую вершину стека в предыдущий элемент

    g_table.entries[hstack].stack = newNode; // Помещаем созданную ноду на вершину стека
}

unsigned int stack_pop(const hstack_t hstack, void* data_out, const unsigned int size)
{
    if (stack_valid_handler(hstack))
        return 0;

    // Проверяем на корректность полученных данных
    if (data_out == NULL || size == 0)
        return 0;

    // Нельзя извлечь из стека то, чего нет
    if (stack_size(hstack) == 0)
        return 0;

    // Получаем информацию по верхушке стека
    stack_t stackPoped = g_table.entries[hstack].stack;

    //  Проверяем, чтобы данные в стеке совпадали с данными для извлечения
    if (stackPoped->size != size)
        return 0;

    // Копируем инфу из верха стека в переменную для вывода
    memcpy(data_out, stackPoped->data, size);

    // Подменяем текущий элемент данными из предыдущего
    g_table.entries[hstack].stack = g_table.entries[hstack].stack->prev;

    // Освобождаем данные и чистим бывший верхний элемент
    free((void*)stackPoped->data);
    free(stackPoped);

    // Возвращаем размер извлеченого элемента
    return size;
}
