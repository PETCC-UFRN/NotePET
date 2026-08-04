#include "TextBuffer.hpp"

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <utility>

using namespace std;

// Detalhe de implementação restrito a este arquivo (file-scope),
// não faz parte do contrato público da classe.
namespace {
constexpr size_t kInitialCapacity = 4;
} // namespace

// =============================================================================
// Construtor TextBuffer
// =============================================================================

TextBuffer::TextBuffer() {
    lines_.emplace_back(); // Inicia com uma linha vazia, cursor em (0, 0)
}

RawLineStore::RawLineStore()
    : data_(make_unique<string[]>(kInitialCapacity)),
      size_(0),
      capacity_(kInitialCapacity) {}

void RawLineStore::append(const string& line) {
    if (size_ == capacity_) {
        grow();
    }
    data_[size_] = line;
    ++size_;
}

void RawLineStore::grow() {
    // Realocação de array dinâmico: dobra a capacidade e 
    // transfere a posse dos elementos automaticamente via std::unique_ptr.
    size_t newCapacity = (capacity_ == 0) ? kInitialCapacity : capacity_ * 2;
    unique_ptr<string[]> newData = make_unique<string[]>(newCapacity);
    for (size_t i = 0; i < size_; ++i) {
        newData[i] = move(data_[i]);
    }
    data_ = move(newData);
    capacity_ = newCapacity;
}

const string& RawLineStore::at(size_t index) const {
    if (index >= size_) {
        throw out_of_range("RawLineStore::at: index out of range");
    }
    return data_[index];
}

size_t RawLineStore::size() const noexcept {
    return size_;
}

size_t RawLineStore::capacity() const noexcept {
    return capacity_;
}

// =============================================================================
// [MISSÃO 2.1 - INÍCIO: Pesquisa sequencial (linear) de substring nas linhas]
// =============================================================================

long TextBuffer::linearSearch(const string& needle) const {
    (void)needle; // remova essa linha depois que implementar a função

    // DICA 0: Siga o exemplo da função 'busca_sequencial' mostrada no material.

    // DICA 1: Percorra todas as linhas do buffer (vetor lines_) utilizando um laço for. 
    // Para isso, use a função size(), que retorna um valor do tipo size_t, 
    // que representa o tamanho do vetor.

    // DICA 2: Use o método .find() da classe std::string, que procura 
    // uma sequência de caracteres dentro de outra string. Esse método 
    // retorna: 
    //     - a posição em que a sequência foi encontrada;
    //     - string::npos se a sequência não for encontrada. 
    //     (npos é uma constante especial, significa "nenhuma posição")

    // DICA 3: Use 'return static_cast<long>(i);' para retornar o índice da linha.
    
    return -1; // para caso a buscar não encontrar o needle
}

// =============================================================================
// [MISSÃO 2.1 - FIM]
// =============================================================================

// =============================================================================
// [MISSÃO 2.2 - INÍCIO: Pesquisa binária por correspondência exata em linhas ordenadas]
// =============================================================================

long TextBuffer::binarySearch(const string& needle) const {
    (void)needle; // Remova essa linha depois que implementar a função.

    // Pré-requisito: o vetor lines_ já deve estar lexicograficamente ordenado.
    // Esta função assume a ordenação e não faz verificações preventivas.

    if (lines_.empty()) {
        return -1;
    } // Boa prática: primeiro verifica se o vetor não está vazio.

    // DICA 0: Siga o exemplo da função 'busca_binaria' mostrada no material.

    // DICA 1: Declare as variáveis 'low' e 'high' com o tipo long.
    // 'high' representa o último índice válido, logo podemos atribuir-lhe o valor de 
    // 'static_cast<long>(lines_.size()) - 1'.

    // DICA 2: Dentro de um laço while, calcule o índice 'mid' a partir de 'low' e 'high'. 
    // Para acessar o elemento desse índice, use 'lines_[static_cast<size_t>(mid)]'.

    // DICA 3: Faça as verificações necessárias para encontrar o 'needle'.

    return -1; // para caso a busca não encontre o 'needle'.
}

// =============================================================================
// [MISSÃO 2.2 - FIM]
// =============================================================================

// =============================================================================
// [MISSÃO 2.3 - INÍCIO: Base de ordenação por inserção (Insertion sort) para ordenação alfabética]
// =============================================================================

void TextBuffer::insertionSort() {
    // DICA: Siga a lógica da função 'insertionSort' mostrada no material, 
    // mas lembre-se de adaptar para o vetor de strings (lines_), assim como voce
    // fez no linearSearch.

    // obs: comparar strings com o operador '>' verifica a ordem alfabética.
}

// =============================================================================
// [MISSÃO 2.3 - FIM]
// =============================================================================


// Cada Command armazena apenas o estado estritamente necessário para desfazer/refazer
// uma edição específica. A execução delega para os mutadores brutos (raw*) para
// não engatilhar novas inserções no histórico acidentalmente.

class InsertCharCommand : public Command {
public:
    InsertCharCommand(Cursor before, Cursor after, char inserted)
        : before_(before), after_(after), inserted_(inserted) {}

    void undo(TextBuffer& buffer) override {
        buffer.rawDeleteCharAt(before_.row, before_.col);
        buffer.cursor_ = before_;
    }

    void redo(TextBuffer& buffer) override {
        buffer.rawInsertCharAt(before_.row, before_.col, inserted_);
        buffer.cursor_ = after_;
    }

private:
    Cursor before_;
    Cursor after_;
    char inserted_;
};

class DeleteCharCommand : public Command {
public:
    DeleteCharCommand(Cursor before, Cursor after, char removed)
        : before_(before), after_(after), removed_(removed) {}

    void undo(TextBuffer& buffer) override {
        buffer.rawInsertCharAt(after_.row, after_.col, removed_);
        buffer.cursor_ = before_;
    }

    void redo(TextBuffer& buffer) override {
        buffer.rawDeleteCharAt(after_.row, after_.col);
        buffer.cursor_ = after_;
    }

private:
    Cursor before_;
    Cursor after_;
    char removed_;
};

class MergeLineCommand : public Command {
public:
    MergeLineCommand(Cursor before, Cursor after, size_t splitColumn)
        : before_(before), after_(after), splitColumn_(splitColumn) {}

    void undo(TextBuffer& buffer) override {
        buffer.rawSplitLineAt(after_.row, splitColumn_);
        buffer.cursor_ = before_;
    }

    void redo(TextBuffer& buffer) override {
        buffer.rawMergeLineIntoPrevious(before_.row);
        buffer.cursor_ = after_;
    }

private:
    Cursor before_;
    Cursor after_;
    size_t splitColumn_;
};

class SplitLineCommand : public Command {
public:
    SplitLineCommand(Cursor before, Cursor after)
        : before_(before), after_(after) {}

    void undo(TextBuffer& buffer) override {
        buffer.rawMergeLineIntoPrevious(after_.row);
        buffer.cursor_ = before_;
    }

    void redo(TextBuffer& buffer) override {
        buffer.rawSplitLineAt(before_.row, before_.col);
        buffer.cursor_ = after_;
    }

private:
    Cursor before_;
    Cursor after_;
};

class DeleteLineCommand : public Command {
public:
    DeleteLineCommand(Cursor before, Cursor after, size_t index, string content)
        : before_(before), after_(after), index_(index), content_(move(content)) {}

    void undo(TextBuffer& buffer) override {
        buffer.rawInsertLineAt(index_, content_);
        buffer.cursor_ = before_;
    }

    void redo(TextBuffer& buffer) override {
        buffer.rawRemoveLineAt(index_);
        buffer.cursor_ = after_;
    }

private:
    Cursor before_;
    Cursor after_;
    size_t index_;
    string content_;
};

void TextBuffer::pushCommand(unique_ptr<Command> command) {
    undoStack_.push(move(command));
    // Uma nova edição do usuário invalida a linha do tempo anterior.
    // Todo o histórico de "refazer" obsoleto deve ser descartado.
    while (!redoStack_.empty()) {
        redoStack_.pop();
    }
}

void TextBuffer::undo() {
    if (undoStack_.empty()) {
        return;
    }
    unique_ptr<Command> command = move(undoStack_.top());
    undoStack_.pop();
    command->undo(*this);
    redoStack_.push(move(command));
}

void TextBuffer::redo() {
    if (redoStack_.empty()) {
        return;
    }
    unique_ptr<Command> command = move(redoStack_.top());
    redoStack_.pop();
    command->redo(*this);
    undoStack_.push(move(command));
}


void TextBuffer::rawSplitLineAt(size_t row, size_t col) {
    auto lineIt = lines_.begin() + static_cast<ptrdiff_t>(row);
    auto splitPoint = lineIt->begin() + static_cast<ptrdiff_t>(col);

    string tail(splitPoint, lineIt->end());
    lineIt->erase(splitPoint, lineIt->end());
    lines_.insert(lineIt + 1, tail);
}

void TextBuffer::rawMergeLineIntoPrevious(size_t row) {
    // Mescla a linha atual no fim da linha anterior e em seguida a remove.
    auto currentIt = lines_.begin() + static_cast<ptrdiff_t>(row);
    auto prevIt = prev(currentIt);
    prevIt->insert(prevIt->end(), currentIt->begin(), currentIt->end());
    lines_.erase(currentIt);
}

void TextBuffer::rawInsertLineAt(size_t index, const string& content) {
    lines_.insert(lines_.begin() + static_cast<ptrdiff_t>(index), content);
}

string TextBuffer::rawRemoveLineAt(size_t index) {
    auto it = lines_.begin() + static_cast<ptrdiff_t>(index);
    string removed = *it;
    lines_.erase(it);
    return removed;
}

void TextBuffer::insertLine() {
    if (lines_.empty()) {
        lines_.emplace_back();
        cursor_ = Cursor{0, 0};
    }

    Cursor before = cursor_;
    rawSplitLineAt(cursor_.row, cursor_.col);
    cursor_.row += 1;
    cursor_.col = 0;

    pushCommand(make_unique<SplitLineCommand>(before, cursor_));
}

void TextBuffer::deleteLine(size_t lineIndex) {
    if (lineIndex >= lines_.size()) {
        return; // Índice inválido, operação ignorada silenciosamente.
    }

    Cursor before = cursor_;
    string removed = rawRemoveLineAt(lineIndex);

    if (lines_.empty()) {
        lines_.emplace_back();
    }
    if (cursor_.row >= lines_.size()) {
        cursor_.row = lines_.size() - 1;
    }
    cursor_.col = min(cursor_.col, lines_[cursor_.row].size());

    pushCommand(make_unique<DeleteLineCommand>(before, cursor_, lineIndex, move(removed)));
}

const string& TextBuffer::getLine(size_t lineIndex) const {
    return lines_.at(lineIndex);
}

size_t TextBuffer::lineCount() const noexcept {
    return lines_.size();
}

size_t TextBuffer::rawInsertCharAt(size_t row, size_t col, char c) {
    auto lineIt = lines_.begin() + static_cast<ptrdiff_t>(row);
    auto pos = lineIt->begin() + static_cast<ptrdiff_t>(col);
    auto insertedIt = lineIt->insert(pos, c);
    
    // A nova coluna é calculada via iteradores (distance) e não deslocamento manual
    // para assegurar coerência absoluta com a STL.
    return static_cast<size_t>(distance(lineIt->begin(), insertedIt)) + 1;
}

char TextBuffer::rawDeleteCharAt(size_t row, size_t col) {
    auto lineIt = lines_.begin() + static_cast<ptrdiff_t>(row);
    auto pos = lineIt->begin() + static_cast<ptrdiff_t>(col);
    char removed = *pos;
    lineIt->erase(pos);
    return removed;
}

void TextBuffer::insertChar(char c) {
    if (lines_.empty()) {
        lines_.emplace_back();
        cursor_ = Cursor{0, 0};
    }

    Cursor before = cursor_;
    size_t newCol = rawInsertCharAt(cursor_.row, cursor_.col, c);
    cursor_.col = newCol;

    pushCommand(make_unique<InsertCharCommand>(before, cursor_, c));
}

void TextBuffer::deleteChar() {
    if (cursor_.col > 0) {
        // Caso básico: deleta o caractere na mesma linha, à esquerda.
        Cursor before = cursor_;
        char removed = rawDeleteCharAt(cursor_.row, cursor_.col - 1);
        cursor_.col -= 1;

        pushCommand(make_unique<DeleteCharCommand>(before, cursor_, removed));
        return;
    }

    if (cursor_.row > 0) {
        // Início de linha: Backspace remove a quebra de linha implícita,
        // concatenando esta linha à linha anterior.
        Cursor before = cursor_;
        size_t prevLen = lines_[cursor_.row - 1].size();
        rawMergeLineIntoPrevious(cursor_.row);
        cursor_.row -= 1;
        cursor_.col = prevLen;

        pushCommand(make_unique<MergeLineCommand>(before, cursor_, prevLen));
        return;
    }

    // Cursor em (0, 0): nada a fazer. Ignorado silenciosamente.
}

void TextBuffer::moveCursorLeft() {
    auto lineIt = lines_.begin() + static_cast<ptrdiff_t>(cursor_.row);
    auto pos = lineIt->begin() + static_cast<ptrdiff_t>(cursor_.col);

    if (pos != lineIt->begin()) {
        --pos;
        cursor_.col = static_cast<size_t>(distance(lineIt->begin(), pos));
    } else if (lineIt != lines_.begin()) {
        auto prevLineIt = prev(lineIt);
        cursor_.row -= 1;
        cursor_.col = prevLineIt->size();
    }
}

void TextBuffer::moveCursorRight() {
    auto lineIt = lines_.begin() + static_cast<ptrdiff_t>(cursor_.row);
    auto pos = lineIt->begin() + static_cast<ptrdiff_t>(cursor_.col);

    if (pos != lineIt->end()) {
        ++pos;
        cursor_.col = static_cast<size_t>(distance(lineIt->begin(), pos));
    } else if (next(lineIt) != lines_.end()) {
        cursor_.row += 1;
        cursor_.col = 0;
    }
}

void TextBuffer::moveCursorUp() {
    if (cursor_.row == 0) {
        return;
    }
    auto lineIt = lines_.begin() + static_cast<ptrdiff_t>(cursor_.row);
    auto prevLineIt = prev(lineIt);
    cursor_.row -= 1;
    cursor_.col = min(cursor_.col, prevLineIt->size());
}

void TextBuffer::moveCursorDown() {
    auto lineIt = lines_.begin() + static_cast<ptrdiff_t>(cursor_.row);
    if (next(lineIt) == lines_.end()) {
        return;
    }
    auto nextLineIt = next(lineIt);
    cursor_.row += 1;
    cursor_.col = min(cursor_.col, nextLineIt->size());
}

Cursor TextBuffer::getCursor() const noexcept {
    return cursor_;
}

// =============================================================================
// [MISSÃO 5.1 - INÍCIO: Ordenação por fusão (Merge sort) para ordenação alfabética] - fazer
// =============================================================================

void TextBuffer::mergeSort() {
    // DICA 0: Siga o exemplo do 'mergeSort' mostrado no material do 1° dia, adaptando para
    // o vetor de strings lines_.
    // Comparar strings com '<=' respeita a ordem alfabética.

    // DICA 1: Essa missão está dividida em 3 grandes funções. As outras duas
    // já estão com o corpo vazio logo abaixo, com estas assinaturas:
    //
    //   // o "dividir": quebra o intervalo em duas metades, ordena cada uma
    //   // recursivamente e depois funde novamente
    //   void mergeSortRange(vector<string>& data,
    //                       size_t left, size_t right,
    //                       vector<string>& scratch);
    //
    //   // o "fundir": junta duas metades já ordenadas em uma só,
    //   // usando o scratch como área de trabalho
    //   void mergeRanges(vector<string>& data,
    //                    size_t left, size_t mid, size_t right,
    //                    vector<string>& scratch);
    //
    // O papel desta função aqui (mergeSort) é só preparar e disparar a recursão.

    // DICA 2: Crie o vetor auxiliar UMA única vez, já com o tamanho certo:
    //   vector<string> scratch(lines_.size());
    // Para disparar a recursão sobre o intervalo completo:
    //   mergeSortRange(lines_, 0, lines_.size() - 1, scratch);

    /*

    PSEUDOCÓDIGO (mergeSort):

    Se lines_ tiver menos de 2 linhas:
        Retorne (já está ordenado)

    Crie o vetor auxiliar 'scratch', com o mesmo tamanho de lines_

    Chame mergeSortRange sobre o intervalo completo:
        do índice 0 até o último índice válido (lines_.size() - 1),
        passando lines_ e o scratch

    */

    insertionSort(); // Provisório: enquanto o merge sort não existe, o Ctrl+O
                     // usa o insertion sort (Missão 2.3). Substitua esta linha
                     // pela sua implementação.
}

void TextBuffer::mergeSortRange(vector<string>& data,
                                 size_t left, size_t right,
                                 vector<string>& scratch) {
    (void)data;    // remova essas 4 linhas depois que implementar a função
    (void)left;
    (void)right;
    (void)scratch;

    // DICA 0: 'left' e 'right' são ÍNDICES (inclusivos) que delimitam o pedaço
    // de 'data' que esta chamada deve ordenar.

    // DICA 1: Calcule o índice do meio somando left à metade da diferença:
    //   size_t mid = left + (right - left) / 2;
    // (essa forma evita transbordo, diferente de (left + right) / 2)

    // DICA 2: Para fundir as duas metades já ordenadas:
    //   mergeRanges(data, left, mid, right, scratch);

    /*

    PSEUDOCÓDIGO (mergeSortRange):

    Se o intervalo tiver 1 elemento ou menos (left >= right):
        Retorne (nada a ordenar)

    Calcule 'mid', o índice do meio entre left e right

    Chame a si mesma para ordenar a metade esquerda (de left até mid)
    Chame a si mesma para ordenar a metade direita  (de mid + 1 até right)
        (repasse o mesmo scratch nas duas chamadas)

    Chame mergeRanges para fundir as duas metades já ordenadas

    */
}

void TextBuffer::mergeRanges(vector<string>& data,
                              size_t left, size_t mid, size_t right,
                              vector<string>& scratch) {
    (void)data;    // remova essas 5 linhas depois que implementar a função
    (void)left;
    (void)mid;
    (void)right;
    (void)scratch;

    // DICA 0: Quando esta função é chamada, os trechos data[left..mid] e
    // data[mid+1..right] já estão ordenados (cada um por si). O objetivo é
    // fundi-los em um único trecho ordenado.

    // DICA 1: Os 3 índices devem ser do tipo size_t. Atenção ao 'k': ele
    // começa em left, NÃO em 0 — o scratch usa as mesmas posições da faixa
    // left..right, e é isso que permite a cópia de volta usar esses mesmos
    // índices.

    // DICA 2: Compare com '<=' (e não '<'): em caso de empate, o elemento
    // da metade esquerda vem primeiro, o que mantém a ordenação estável.

    /*

    PSEUDOCÓDIGO (mergeRanges):

    Crie 3 índices:
        i começa em left      (percorre a metade esquerda)
        j começa em mid + 1   (percorre a metade direita)
        k começa em left      (posição de escrita no scratch)

    Enquanto as duas metades tiverem elementos (i <= mid E j <= right):
        Se data[i] <= data[j]:
            Copie data[i] para scratch[k]; avance i e k
        Senão:
            Copie data[j] para scratch[k]; avance j e k

    Enquanto sobrar elemento na metade esquerda (i <= mid):
        Copie data[i] para scratch[k]; avance i e k

    Enquanto sobrar elemento na metade direita (j <= right):
        Copie data[j] para scratch[k]; avance j e k

    Para cada índice x de left até right:
        Copie scratch[x] de volta para data[x]

    */
}

// =============================================================================
// [MISSÃO 5.1 - FIM]
// =============================================================================

// =============================================================================
// Helpers estáticos de infraestrutura e carregamento de arquivos
// =============================================================================

void TextBuffer::loadLines(const vector<string>& lines) {
    // Utiliza a estrutura base do RawLineStore (Missão 1.1) durante o processo didático
    // de ingestão de dados, e em seguida transfere o conteúdo para o std::vector principal.
    RawLineStore rawStore;
    for (const auto& line : lines) {
        rawStore.append(line);
    }

    lines_.clear();
    lines_.reserve(rawStore.size());
    for (size_t i = 0; i < rawStore.size(); ++i) {
        lines_.push_back(rawStore.at(i));
    }
    if (lines_.empty()) {
        lines_.emplace_back();
    }

    cursor_ = Cursor{0, 0};
    while (!undoStack_.empty()) {
        undoStack_.pop();
    }
    while (!redoStack_.empty()) {
        redoStack_.pop();
    }
}

const vector<string>& TextBuffer::lines() const noexcept {
    return lines_;
}