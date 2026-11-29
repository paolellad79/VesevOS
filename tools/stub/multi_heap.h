// stub per la verifica di sintassi (firme come components/heap/include/multi_heap.h di ESP-IDF 5.5)
#pragma once
#include <stddef.h>
typedef struct multi_heap_info* multi_heap_handle_t;
multi_heap_handle_t multi_heap_register(void* start, size_t size);
void* multi_heap_malloc(multi_heap_handle_t heap, size_t size);
void* multi_heap_realloc(multi_heap_handle_t heap, void* p, size_t size);
void multi_heap_free(multi_heap_handle_t heap, void* p);
size_t multi_heap_get_allocated_size(multi_heap_handle_t heap, void* p);
size_t multi_heap_free_size(multi_heap_handle_t heap);
