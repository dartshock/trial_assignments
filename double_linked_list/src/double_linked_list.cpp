#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

struct ListNode {              // ListNode модифицировать нельзя
    ListNode* prev = nullptr;  // указатель на предыдущий элемент или nullptr
    ListNode* next = nullptr;  // указатель на следующий элемент или nullptr
    ListNode* rand = nullptr;  // указатель на произвольный элемент данного
                               // списка, либо `nullptr`
    std::string data;          // произвольные пользовательские данные
};

struct SerializedNode {
    std::string data;
    int rand_indx;
};

ListNode* DeserializeList(const std::vector<SerializedNode>& serialized_nodes) {
    if (serialized_nodes.empty()) {
        return nullptr;
    }
    ListNode* head = new ListNode();
    std::vector<ListNode*> indx_to_node;
    indx_to_node.reserve(serialized_nodes.size());
    {  // строим двусвязный список
        ListNode* current = head;
        for (int i = 0; i < serialized_nodes.size(); ++i) {
            ListNode* new_node = new ListNode();
            new_node->prev = current;
            new_node->data = serialized_nodes[i].data;
            current->next = new_node;

            current = new_node;
            indx_to_node.push_back(new_node);
        }
    }
    {  // присваиваем rand узлам
        ListNode* current = head->next;
        for (int i = 0; i < serialized_nodes.size(); ++i) {
            if (serialized_nodes[i].rand_indx != -1) {
                current->rand = indx_to_node[serialized_nodes[i].rand_indx];
            }
            current = current->next;
        }
    }
    return head;
}

ListNode* ReadListFromTextFile(const std::string& file_name) {
    std::ifstream input(file_name, std::ios::in);
    if (!input.is_open()) {
        return nullptr;
    }
    std::vector<SerializedNode> serialized_nodes;
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty()) {
            auto semicolon_pos = line.find_last_of(';');
            std::string data = line.substr(0, semicolon_pos);
            int indx = std::stoi(line.substr(semicolon_pos + 1));
            serialized_nodes.emplace_back(
                SerializedNode{.data = std::move(data), .rand_indx = indx});
        }
    }
    input.close();

    return DeserializeList(serialized_nodes);
}

ListNode* ReadListFromBinaryFile(const std::string& file_name) {
    std::ifstream input(file_name, std::ios::in | std::ios::binary);
    if (!input.is_open()) {
        return nullptr;
    }

    size_t nodes = 0;
    input.read(reinterpret_cast<char*>(&nodes), sizeof(nodes));

    std::vector<SerializedNode> serialized_nodes;
    serialized_nodes.reserve(nodes);

    for (size_t i = 0; i < nodes; ++i) {
        size_t data_size;
        input.read(reinterpret_cast<char*>(&data_size), sizeof(data_size));

        std::string data;
        data.resize(data_size);
        input.read(&data[0], data_size);

        int rand_indx;
        input.read(reinterpret_cast<char*>(&rand_indx), sizeof(rand_indx));

        serialized_nodes.emplace_back(
            SerializedNode{.data = std::move(data), .rand_indx = rand_indx});
    }

    input.close();

    return DeserializeList(serialized_nodes);
}

std::vector<SerializedNode> SerializeList(const ListNode* head) {
    std::vector<SerializedNode> serialized_nodes;
    std::unordered_map<ListNode*, int> node_to_indx;
    {  // сериализуем data двусвязного списка + переводим rand в индекс
        ListNode* current = head->next;
        int indx = 0;
        while (current) {
            serialized_nodes.emplace_back(
                SerializedNode{.data = current->data, .rand_indx = -1});
            node_to_indx[current] = indx;
            indx++;
            current = current->next;
        }
    }
    {  // сериализуем rand
        ListNode* current = head->next;
        for (int i = 0; i < serialized_nodes.size(); ++i) {
            int rand_indx;
            if (current->rand != nullptr) {
                rand_indx = node_to_indx[current->rand];
            } else {
                rand_indx = -1;
            }
            serialized_nodes[i].rand_indx = rand_indx;
            current = current->next;
        }
    }

    return serialized_nodes;
}

void WriteListToBinaryFile(const ListNode* head, const std::string& file_name) {
    if (head == nullptr) {
        return;
    }
    auto serialized_nodes = SerializeList(head);

    std::ofstream output(file_name, std::ios::out | std::ios::binary);
    if (output.is_open()) {
        size_t nodes = serialized_nodes.size();

        output.write(reinterpret_cast<char*>(&nodes), sizeof(nodes));

        for (const auto& node : serialized_nodes) {
            size_t data_size = node.data.size();
            output.write(reinterpret_cast<char*>(&data_size),
                         sizeof(data_size));

            output.write(node.data.c_str(), data_size);

            output.write(reinterpret_cast<const char*>(&node.rand_indx),
                         sizeof(node.rand_indx));
        }
    }

    output.close();
}

void DeleteList(ListNode* head) {
    ListNode* current = head;
    while (current) {
        ListNode* next_node = current->next;
        delete current;
        current = next_node;
    }
}
}  // namespace

int main() {
    ListNode* head = ReadListFromTextFile("inlet.in");
    WriteListToBinaryFile(head, "outlet.out");
    DeleteList(head);

    return 0;
}