#include <iostream>
#include <queue>
#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <chrono>

using namespace std;

// Documento a ser impresso
struct Document {
    int id;
    string name;
    int pages;     // número de páginas
    chrono::steady_clock::time_point arrival;
};

// Comparador opcional para priorizar documentos menores
struct CompareDoc {
    bool operator()(const Document& a, const Document& b) const {
        return a.pages > b.pages; // menor número de páginas tem prioridade
    }
};

priority_queue<Document, vector<Document>, CompareDoc> printQueue;
mutex mtx;
condition_variable cv;
atomic<bool> running(true);
atomic<int> next_id(1);

// Thread da impressora
void printer_thread() {
    while (true) {
        unique_lock<mutex> lock(mtx);
        cv.wait(lock, [] {
            return !printQueue.empty() || !running.load();
        });

        if (!running && printQueue.empty()) {
            cout << "[Impressora] Encerrando, fila vazia.\n";
            break;
        }

        Document doc = printQueue.top();
        printQueue.pop();
        lock.unlock();

        cout << "\n[Impressora] Iniciando impressão do documento ID=" 
             << doc.id << " (" << doc.name << "), "
             << doc.pages << " páginas.\n";

        // Simula impressão: 1 segundo por página
        for (int i = 1; i <= doc.pages; i++) {
            cout << "[Impressora] Página " << i << "/" << doc.pages << "...\n";
            this_thread::sleep_for(1s);
        }

        cout << "[Impressora] Impressão concluída do documento ID=" 
             << doc.id << ".\n";
    }
}

// Mostra fila atual
void mostrarFila() {
    lock_guard<mutex> lock(mtx);
    if (printQueue.empty()) {
        cout << "Fila vazia.\n";
        return;
    }

    auto copy = printQueue;
    cout << "\n--- FILA DE IMPRESSÃO ---\n";
    while (!copy.empty()) {
        Document d = copy.top();
        copy.pop();
        cout << "ID=" << d.id << " | Nome=" << d.name 
             << " | Páginas=" << d.pages << "\n";
    }
    cout << "--------------------------\n";
}

int main() {
    cout << "===== SPOOL DE IMPRESSÃO (C++) =====\n";
    cout << "Compilar: g++ -std=c++17 -pthread spool.cpp -o spool\n\n";

    thread printer(printer_thread);

    bool exitFlag = false;
    while (!exitFlag) {
        cout << "\nOpções:\n"
             << "1 - Adicionar documento à fila\n"
             << "2 - Mostrar fila de impressão\n"
             << "3 - Adicionar documentos de teste\n"
             << "4 - Encerrar sistema\n"
             << "Escolha: ";

        int op;
        cin >> op;

        if (op == 1) {
            Document doc;
            doc.id = next_id++;
            cout << "Nome do documento: ";
            cin.ignore();
            getline(cin, doc.name);

            cout << "Número de páginas: ";
            cin >> doc.pages;

            doc.arrival = chrono::steady_clock::now();

            {
                lock_guard<mutex> lock(mtx);
                printQueue.push(doc);
            }
            cv.notify_one();

            cout << "Documento adicionado (ID=" << doc.id << ").\n";

        } else if (op == 2) {
            mostrarFila();

        } else if (op == 3) {
            // Adiciona 3 documentos para teste
            for (int i = 0; i < 3; i++) {
                Document doc;
                doc.id = next_id++;
                doc.name = "DocTeste" + to_string(doc.id);
                doc.pages = 1 + (doc.id * 3) % 10;
                doc.arrival = chrono::steady_clock::now();

                {
                    lock_guard<mutex> lock(mtx);
                    printQueue.push(doc);
                }
            }
            cv.notify_one();
            cout << "3 documentos de teste adicionados!\n";

        } else if (op == 4) {
            cout << "Encerrando sistema...\n";
            running = false;
            cv.notify_all();
            exitFlag = true;

        } else {
            cout << "Opção inválida.\n";
        }
    }

    if (printer.joinable()) printer.join();

    cout << "Sistema encerrado.\n";
    return 0;
}

