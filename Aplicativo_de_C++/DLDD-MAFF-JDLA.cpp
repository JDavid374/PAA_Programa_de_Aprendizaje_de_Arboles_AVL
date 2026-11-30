
// clang-format off
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cerrno>
#include <cfloat>
#include <commdlg.h>
#include <conio.h>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
// clang-format on

using namespace std;

void gotoxy(SHORT x, SHORT y) {
  COORD pos = {x, y};
  SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos);
}

// ============================================================================
// CAPA 1: CONFIGURACION DE CONSOLA, UTILIDADES NUMERICAS Y CONTRATO DE TRAZAS
// ============================================================================

void initConsoleEnvironment() {
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);
  SetConsoleTitleA("PAA - Programa de Aprendizaje de Arboles AVL");
}

string getExeDirectory98() {
  char buf[MAX_PATH];
  DWORD len = GetModuleFileNameA(NULL, buf, MAX_PATH);
  string dir = "";
  if (len > 0) {
    string full(buf, len);
    size_t pos = full.find_last_of("\\/");
    if (pos != string::npos) {
      dir = full.substr(0, pos);
    }
  }
  return dir;
}

bool hasTxtExtension98(const string &path) {
  bool valid = false;
  if (path.size() >= 4) {
    string ext = path.substr(path.size() - 4);
    string lower = "";
    for (size_t i = 0; i < ext.size(); ++i) {
      char ch = ext[i];
      if (ch >= 'A' && ch <= 'Z') {
        ch = static_cast<char>(ch - 'A' + 'a');
      }
      lower += ch;
    }
    valid = (lower == ".txt");
  }
  return valid;
}

bool openTxtFileDialog(bool isSave, const string &defaultName,
                       string &outPath) {
  char fileBuf[MAX_PATH];
  size_t i = 0;
  while (i < MAX_PATH) {
    fileBuf[i] = '\0';
    ++i;
  }
  if (isSave && !defaultName.empty()) {
    size_t copyLen = defaultName.size();
    if (copyLen >= MAX_PATH) {
      copyLen = MAX_PATH - 1;
    }
    size_t j = 0;
    while (j < copyLen) {
      fileBuf[j] = defaultName[j];
      ++j;
    }
    fileBuf[copyLen] = '\0';
  }

  string initDir = getExeDirectory98();
  OPENFILENAMEA ofn;
  ZeroMemory(&ofn, sizeof(ofn));
  ofn.lStructSize = sizeof(ofn);
  ofn.hwndOwner = GetConsoleWindow();
  ofn.lpstrFilter = "Archivos de texto (*.txt)\0*.txt\0";
  ofn.lpstrFile = fileBuf;
  ofn.nMaxFile = MAX_PATH;
  ofn.lpstrDefExt = "txt";
  if (!initDir.empty()) {
    ofn.lpstrInitialDir = initDir.c_str();
  }

  BOOL ok = FALSE;
  if (isSave) {
    ofn.lpstrTitle = "Guardar arbol AVL (.txt)";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    ok = GetSaveFileNameA(&ofn);
  } else {
    ofn.lpstrTitle = "Cargar arbol AVL (.txt)";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    ok = GetOpenFileNameA(&ofn);
  }

  bool selected = false;
  if (ok != FALSE) {
    string chosen = string(fileBuf);
    if (!chosen.empty()) {
      if (!hasTxtExtension98(chosen)) {
        MessageBoxA(GetConsoleWindow(),
                    "Solo se permiten archivos con extension .txt.",
                    "Archivo no permitido", MB_OK | MB_ICONWARNING);
      } else {
        outPath = chosen;
        selected = true;
      }
    }
  }
  return selected;
}

bool isFiniteDouble(double value) {
  return (value == value) && (value >= -DBL_MAX) && (value <= DBL_MAX);
}

double normalizeDouble(double value) {
  if (value == 0.0) {
    return 0.0;
  }
  return value;
}

string trimWhitespace(const string &text) {
  size_t start = 0;
  while (start < text.size() && (text[start] == ' ' || text[start] == '\t' ||
                                 text[start] == '\r' || text[start] == '\n')) {
    ++start;
  }
  size_t end = text.size();
  while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                         text[end - 1] == '\r' || text[end - 1] == '\n')) {
    --end;
  }
  return text.substr(start, end - start);
}

bool parseNumericInput(const string &raw, double &outValue) {
  string trimmed = trimWhitespace(raw);
  if (trimmed.empty()) {
    return false;
  }

  errno = 0;
  char *endPtr = NULL;
  double parsed = strtod(trimmed.c_str(), &endPtr);

  if (endPtr == trimmed.c_str() || *endPtr != '\0') {
    return false;
  }
  if (errno == ERANGE || !isFiniteDouble(parsed)) {
    return false;
  }

  outValue = normalizeDouble(parsed);
  return true;
}

string formatForStorage(double value) {
  value = normalizeDouble(value);
  ostringstream oss;
  oss << setprecision(17) << value;
  return oss.str();
}

string formatForDisplay(double value, size_t maxWidth) {
  value = normalizeDouble(value);
  ostringstream oss;
  oss << setprecision(15) << value;
  string result = oss.str();

  if (maxWidth > 0 && result.size() > maxWidth) {
    if (maxWidth <= 3) {
      return result.substr(0, maxWidth);
    }
    return result.substr(0, maxWidth - 3) + "...";
  }
  return result;
}

string formatForDisplay(double value) { return formatForDisplay(value, 0); }

struct RotationType {
  enum Value { NONE = 0, LL = 1, RR = 2, LR = 3, RL = 4 };
};

struct NodeStateHighlight {
  enum Value {
    NORMAL = 0,
    VISIT = 1,
    TARGET = 2,
    INSERTED = 3,
    UNBALANCED = 4,
    PIVOT = 5,
    MODIFIED = 6,
    DELETED = 7,
    INACTIVE = 8
  };
};

struct SnapshotNode {
  int id;
  double value;
  int height;
  int balanceFactor;
  bool active;
  int parentId;
  int leftId;
  int rightId;
  NodeStateHighlight::Value highlight;

  SnapshotNode()
      : id(0), value(0.0), height(0), balanceFactor(0), active(true),
        parentId(-1), leftId(-1), rightId(-1),
        highlight(NodeStateHighlight::NORMAL) {}

  SnapshotNode(int nodeId, double nodeValue, int nodeHeight, int nodeBf,
               bool nodeActive, int nodeParentId, int nodeLeftId,
               int nodeRightId, NodeStateHighlight::Value nodeHighlight)
      : id(nodeId), value(nodeValue), height(nodeHeight), balanceFactor(nodeBf),
        active(nodeActive), parentId(nodeParentId), leftId(nodeLeftId),
        rightId(nodeRightId), highlight(nodeHighlight) {}
};

struct OperationStep {
  int stepIndex;
  string actionTitle;
  string explanation;
  RotationType::Value rotationType;
  int unbalancedNodeId;
  vector<SnapshotNode> nodes;

  OperationStep()
      : stepIndex(0), actionTitle(""), explanation(""),
        rotationType(RotationType::NONE), unbalancedNodeId(-1), nodes() {}
};

struct TreeStats {
  int totalNodes;
  int activeNodes;
  int inactiveNodes;
  int treeHeight;
  bool isBalanced;

  TreeStats()
      : totalNodes(0), activeNodes(0), inactiveNodes(0), treeHeight(0),
        isBalanced(true) {}
};

struct OperationReport {
  bool success;
  string operationName;
  string message;
  RotationType::Value finalRotation;
  vector<OperationStep> steps;
  TreeStats statsAfter;

  OperationReport()
      : success(false), operationName(""), message(""),
        finalRotation(RotationType::NONE), steps(), statsAfter() {}
};

// ============================================================================
// CAPA 2: DOMINIO AVL (Etapa 2: Estructura base, busqueda y recorridos)
// ============================================================================

struct TraversalItem {
  int id;
  double value;
  bool active;

  TraversalItem() : id(0), value(0.0), active(true) {}
  TraversalItem(int itemId, double itemValue, bool itemActive)
      : id(itemId), value(itemValue), active(itemActive) {}
};

struct NodeQueryResult {
  bool found;
  int id;
  double value;
  bool active;
  bool blockedByAncestor;
  bool operationallyBlocked;
  int height;
  int balanceFactor;
  int depth;
  bool hasParent;
  double parentValue;
  int parentId;
  bool hasLeft;
  double leftValue;
  int leftId;
  bool hasRight;
  double rightValue;
  int rightId;
  string message;

  NodeQueryResult()
      : found(false), id(-1), value(0.0), active(false),
        blockedByAncestor(false), operationallyBlocked(false), height(0),
        balanceFactor(0), depth(0), hasParent(false), parentValue(0.0),
        parentId(-1), hasLeft(false), leftValue(0.0), leftId(-1),
        hasRight(false), rightValue(0.0), rightId(-1), message("") {}
};

struct SerializedNodeRecord {
  int idx;
  int id;
  double value;
  bool active;
  int leftIdx;
  int rightIdx;

  SerializedNodeRecord()
      : idx(-1), id(0), value(0.0), active(true), leftIdx(-1), rightIdx(-1) {}

  SerializedNodeRecord(int rIdx, int rId, double rVal, bool rActive, int rLeft,
                       int rRight)
      : idx(rIdx), id(rId), value(rVal), active(rActive), leftIdx(rLeft),
        rightIdx(rRight) {}
};

struct AVLNode {
  int id;
  double value;
  AVLNode *left;
  AVLNode *right;
  AVLNode *parent;
  int height;
  int balanceFactor;
  bool active;

  AVLNode(int nodeId, double nodeValue, AVLNode *nodeParent)
      : id(nodeId), value(nodeValue), left(NULL), right(NULL),
        parent(nodeParent), height(1), balanceFactor(0), active(true) {}
};

class AVLTree {
private:
  AVLNode *root;
  int nextNodeId;

  // Prohibir copia y asignacion en C++98 para evitar double-free
  AVLTree(const AVLTree &);
  AVLTree &operator=(const AVLTree &);

  void destroySubtree(AVLNode *node) {
    if (node != NULL) {
      destroySubtree(node->left);
      destroySubtree(node->right);
      delete node;
    }
  }

  int getHeight(const AVLNode *node) const {
    if (node == NULL) {
      return 0;
    } else {
      return node->height;
    }
  }

  int getBalanceFactor(const AVLNode *node) const {
    if (node == NULL) {
      return 0;
    } else {
      return getHeight(node->left) - getHeight(node->right);
    }
  }

  void updateNodeMetrics(AVLNode *node) {
    if (node != NULL) {
      int leftH = getHeight(node->left);
      int rightH = getHeight(node->right);
      node->height = 1 + std::max(leftH, rightH);
      node->balanceFactor = leftH - rightH;
    }
  }

  AVLNode *findNodeInternal(double value) const {
    AVLNode *current = root;
    AVLNode *found = NULL;
    bool keepSearching = true;
    while (current != NULL && keepSearching) {
      if (value == current->value) {
        found = current;
        keepSearching = false;
      } else if (value < current->value) {
        current = current->left;
      } else {
        current = current->right;
      }
    }
    return found;
  }

  AVLNode *findMin(AVLNode *subtree) const {
    AVLNode *current = subtree;
    if (current != NULL) {
      while (current->left != NULL) {
        current = current->left;
      }
    }
    return current;
  }

  bool isNodeBlockedInternal(const AVLNode *node) const {
    const AVLNode *cursor = node;
    bool blocked = false;
    while (cursor != NULL && !blocked) {
      if (!cursor->active) {
        blocked = true;
      } else {
        cursor = cursor->parent;
      }
    }
    return blocked;
  }

  bool hasInactiveAncestor(const AVLNode *node) const {
    if (node == NULL) {
      return false;
    } else {
      return isNodeBlockedInternal(node->parent);
    }
  }

  void setSubtreeActiveState(
      AVLNode *node, bool newState, NodeStateHighlight::Value hlType,
      vector<pair<int, NodeStateHighlight::Value> > &affectedHl,
      int &affectedCount) {
    if (node != NULL) {
      node->active = newState;
      affectedHl.push_back(make_pair(node->id, hlType));
      ++affectedCount;
      setSubtreeActiveState(node->left, newState, hlType, affectedHl,
                            affectedCount);
      setSubtreeActiveState(node->right, newState, hlType, affectedHl,
                            affectedCount);
    }
  }

  bool wouldInsertHitInactiveAncestor(double value) const {
    const AVLNode *current = root;
    bool hitInactive = false;
    bool stop = false;
    while (current != NULL && !stop) {
      if (!current->active) {
        hitInactive = true;
        stop = true;
      } else if (value == current->value) {
        stop = true;
      } else if (value < current->value) {
        current = current->left;
      } else {
        current = current->right;
      }
    }
    return hitInactive;
  }

  void replaceNodeWithSuccessor(AVLNode *target, AVLNode *succ,
                                AVLNode *&rebalanceStart) {
    if (target != NULL && succ != NULL) {
      AVLNode *targetParent = target->parent;
      AVLNode *targetLeft = target->left;
      AVLNode *targetRight = target->right;

      if (succ->parent == target) {
        succ->parent = targetParent;
        if (targetParent == NULL) {
          root = succ;
        } else if (targetParent->left == target) {
          targetParent->left = succ;
        } else {
          targetParent->right = succ;
        }

        succ->left = targetLeft;
        if (targetLeft != NULL) {
          targetLeft->parent = succ;
        }

        rebalanceStart = succ;
      } else {
        AVLNode *succParent = succ->parent;
        AVLNode *succRight = succ->right;

        succParent->left = succRight;
        if (succRight != NULL) {
          succRight->parent = succParent;
        }

        succ->parent = targetParent;
        if (targetParent == NULL) {
          root = succ;
        } else if (targetParent->left == target) {
          targetParent->left = succ;
        } else {
          targetParent->right = succ;
        }

        succ->left = targetLeft;
        if (targetLeft != NULL) {
          targetLeft->parent = succ;
        }

        succ->right = targetRight;
        if (targetRight != NULL) {
          targetRight->parent = succ;
        }

        rebalanceStart = succParent;
      }

      target->left = NULL;
      target->right = NULL;
      target->parent = NULL;
    }
  }

  AVLNode *rotateLeft(AVLNode *x) {
    AVLNode *y = x->right;
    AVLNode *t2 = y->left;
    AVLNode *grandParent = x->parent;

    y->left = x;
    x->parent = y;

    x->right = t2;
    if (t2 != NULL) {
      t2->parent = x;
    }

    y->parent = grandParent;
    if (grandParent == NULL) {
      root = y;
    } else if (grandParent->left == x) {
      grandParent->left = y;
    } else {
      grandParent->right = y;
    }

    updateNodeMetrics(x);
    updateNodeMetrics(y);
    return y;
  }

  AVLNode *rotateRight(AVLNode *y) {
    AVLNode *x = y->left;
    AVLNode *t2 = x->right;
    AVLNode *grandParent = y->parent;

    x->right = y;
    y->parent = x;

    y->left = t2;
    if (t2 != NULL) {
      t2->parent = y;
    }

    x->parent = grandParent;
    if (grandParent == NULL) {
      root = x;
    } else if (grandParent->left == y) {
      grandParent->left = x;
    } else {
      grandParent->right = x;
    }

    updateNodeMetrics(y);
    updateNodeMetrics(x);
    return x;
  }

  void
  appendStep(OperationReport &report, int &stepIdx, const string &title,
             const string &explanation, RotationType::Value rotType,
             int unbalancedId,
             const vector<pair<int, NodeStateHighlight::Value> > &hl) const {
    OperationStep step;
    step.stepIndex = stepIdx;
    ++stepIdx;
    step.actionTitle = title;
    step.explanation = explanation;
    step.rotationType = rotType;
    step.unbalancedNodeId = unbalancedId;
    step.nodes = captureSnapshot(hl);
    report.steps.push_back(step);
  }

  void rebalanceUpward(AVLNode *start, OperationReport &report, int &stepIdx) {
    AVLNode *cursor = start;
    while (cursor != NULL) {
      updateNodeMetrics(cursor);
      int bf = cursor->balanceFactor;

      if (bf > 1) {
        int leftBf = getBalanceFactor(cursor->left);
        if (leftBf >= 0) {
          vector<pair<int, NodeStateHighlight::Value> > preHl;
          preHl.push_back(
              make_pair(cursor->id, NodeStateHighlight::UNBALANCED));
          preHl.push_back(
              make_pair(cursor->left->id, NodeStateHighlight::PIVOT));
          appendStep(report, stepIdx, "Desequilibrio LL detectado",
                     "Nodo " + formatForDisplay(cursor->value) +
                         " tiene FE = +2 y su hijo izquierdo " +
                         formatForDisplay(cursor->left->value) +
                         " tiene FE >= 0. Se aplicara rotacion simple a la "
                         "derecha (LL).",
                     RotationType::LL, cursor->id, preHl);

          AVLNode *newRoot = rotateRight(cursor);
          report.finalRotation = RotationType::LL;

          vector<pair<int, NodeStateHighlight::Value> > postHl;
          postHl.push_back(make_pair(newRoot->id, NodeStateHighlight::PIVOT));
          appendStep(
              report, stepIdx, "Rotacion LL completada",
              "Rotacion simple derecha completada. Nueva raiz del subarbol: " +
                  formatForDisplay(newRoot->value) + ".",
              RotationType::LL, -1, postHl);

          cursor = newRoot->parent;
        } else {
          vector<pair<int, NodeStateHighlight::Value> > preHl;
          preHl.push_back(
              make_pair(cursor->id, NodeStateHighlight::UNBALANCED));
          preHl.push_back(
              make_pair(cursor->left->id, NodeStateHighlight::PIVOT));
          appendStep(report, stepIdx, "Desequilibrio LR detectado",
                     "Nodo " + formatForDisplay(cursor->value) +
                         " tiene FE = +2 y su hijo izquierdo " +
                         formatForDisplay(cursor->left->value) +
                         " tiene FE < 0. Se aplicara rotacion doble "
                         "Izquierda-Derecha (LR).",
                     RotationType::LR, cursor->id, preHl);

          AVLNode *midRoot = rotateLeft(cursor->left);
          vector<pair<int, NodeStateHighlight::Value> > midHl;
          midHl.push_back(
              make_pair(cursor->id, NodeStateHighlight::UNBALANCED));
          midHl.push_back(make_pair(midRoot->id, NodeStateHighlight::PIVOT));
          appendStep(report, stepIdx, "Rotacion LR (Paso 1/2: Izquierda)",
                     "Primera rotacion (izquierda) aplicada sobre el hijo "
                     "izquierdo; " +
                         formatForDisplay(midRoot->value) +
                         " sube como hijo izquierdo de " +
                         formatForDisplay(cursor->value) + ".",
                     RotationType::LR, cursor->id, midHl);

          AVLNode *newRoot = rotateRight(cursor);
          report.finalRotation = RotationType::LR;

          vector<pair<int, NodeStateHighlight::Value> > postHl;
          postHl.push_back(make_pair(newRoot->id, NodeStateHighlight::PIVOT));
          appendStep(report, stepIdx, "Rotacion LR (Paso 2/2: Derecha)",
                     "Segunda rotacion (derecha) completada. Nueva raiz del "
                     "subarbol: " +
                         formatForDisplay(newRoot->value) + ".",
                     RotationType::LR, -1, postHl);

          cursor = newRoot->parent;
        }
      } else if (bf < -1) {
        int rightBf = getBalanceFactor(cursor->right);
        if (rightBf <= 0) {
          vector<pair<int, NodeStateHighlight::Value> > preHl;
          preHl.push_back(
              make_pair(cursor->id, NodeStateHighlight::UNBALANCED));
          preHl.push_back(
              make_pair(cursor->right->id, NodeStateHighlight::PIVOT));
          appendStep(report, stepIdx, "Desequilibrio RR detectado",
                     "Nodo " + formatForDisplay(cursor->value) +
                         " tiene FE = -2 y su hijo derecho " +
                         formatForDisplay(cursor->right->value) +
                         " tiene FE <= 0. Se aplicara rotacion simple a la "
                         "izquierda (RR).",
                     RotationType::RR, cursor->id, preHl);

          AVLNode *newRoot = rotateLeft(cursor);
          report.finalRotation = RotationType::RR;

          vector<pair<int, NodeStateHighlight::Value> > postHl;
          postHl.push_back(make_pair(newRoot->id, NodeStateHighlight::PIVOT));
          appendStep(report, stepIdx, "Rotacion RR completada",
                     "Rotacion simple izquierda completada. Nueva raiz del "
                     "subarbol: " +
                         formatForDisplay(newRoot->value) + ".",
                     RotationType::RR, -1, postHl);

          cursor = newRoot->parent;
        } else {
          vector<pair<int, NodeStateHighlight::Value> > preHl;
          preHl.push_back(
              make_pair(cursor->id, NodeStateHighlight::UNBALANCED));
          preHl.push_back(
              make_pair(cursor->right->id, NodeStateHighlight::PIVOT));
          appendStep(report, stepIdx, "Desequilibrio RL detectado",
                     "Nodo " + formatForDisplay(cursor->value) +
                         " tiene FE = -2 y su hijo derecho " +
                         formatForDisplay(cursor->right->value) +
                         " tiene FE > 0. Se aplicara rotacion doble "
                         "Derecha-Izquierda (RL).",
                     RotationType::RL, cursor->id, preHl);

          AVLNode *midRoot = rotateRight(cursor->right);
          vector<pair<int, NodeStateHighlight::Value> > midHl;
          midHl.push_back(
              make_pair(cursor->id, NodeStateHighlight::UNBALANCED));
          midHl.push_back(make_pair(midRoot->id, NodeStateHighlight::PIVOT));
          appendStep(
              report, stepIdx, "Rotacion RL (Paso 1/2: Derecha)",
              "Primera rotacion (derecha) aplicada sobre el hijo derecho; " +
                  formatForDisplay(midRoot->value) +
                  " sube como hijo derecho de " +
                  formatForDisplay(cursor->value) + ".",
              RotationType::RL, cursor->id, midHl);

          AVLNode *newRoot = rotateLeft(cursor);
          report.finalRotation = RotationType::RL;

          vector<pair<int, NodeStateHighlight::Value> > postHl;
          postHl.push_back(make_pair(newRoot->id, NodeStateHighlight::PIVOT));
          appendStep(report, stepIdx, "Rotacion RL (Paso 2/2: Izquierda)",
                     "Segunda rotacion (izquierda) completada. Nueva raiz del "
                     "subarbol: " +
                         formatForDisplay(newRoot->value) + ".",
                     RotationType::RL, -1, postHl);

          cursor = newRoot->parent;
        }
      } else {
        cursor = cursor->parent;
      }
    }
  }

  bool verifySubtreeInvariants(const AVLNode *node,
                               const AVLNode *expectedParent, bool hasMin,
                               double minVal, bool hasMax, double maxVal,
                               int &computedHeight) const {
    if (node == NULL) {
      computedHeight = 0;
      return true;
    }
    if (node->parent != expectedParent) {
      return false;
    }
    if (hasMin && !(node->value > minVal)) {
      return false;
    }
    if (hasMax && !(node->value < maxVal)) {
      return false;
    }

    int leftH = 0;
    int rightH = 0;
    bool leftOk = verifySubtreeInvariants(node->left, node, hasMin, minVal,
                                          true, node->value, leftH);
    bool rightOk = verifySubtreeInvariants(node->right, node, true, node->value,
                                           hasMax, maxVal, rightH);
    if (!leftOk || !rightOk) {
      return false;
    }

    int expectedHeight = 1 + std::max(leftH, rightH);
    int expectedBf = leftH - rightH;
    if (node->height != expectedHeight || node->balanceFactor != expectedBf) {
      return false;
    }
    if (expectedBf < -1 || expectedBf > 1) {
      return false;
    }

    computedHeight = expectedHeight;
    return true;
  }

  void collectPreorder(const AVLNode *node, vector<TraversalItem> &out) const {
    if (node != NULL) {
      out.push_back(TraversalItem(node->id, node->value, node->active));
      collectPreorder(node->left, out);
      collectPreorder(node->right, out);
    }
  }

  void collectInorder(const AVLNode *node, vector<TraversalItem> &out) const {
    if (node != NULL) {
      collectInorder(node->left, out);
      out.push_back(TraversalItem(node->id, node->value, node->active));
      collectInorder(node->right, out);
    }
  }

  void collectPostorder(const AVLNode *node, vector<TraversalItem> &out) const {
    if (node != NULL) {
      collectPostorder(node->left, out);
      collectPostorder(node->right, out);
      out.push_back(TraversalItem(node->id, node->value, node->active));
    }
  }

  void collectStats(const AVLNode *node, TreeStats &stats) const {
    if (node != NULL) {
      ++stats.totalNodes;
      if (node->active) {
        ++stats.activeNodes;
      } else {
        ++stats.inactiveNodes;
      }
      if (node->balanceFactor < -1 || node->balanceFactor > 1) {
        stats.isBalanced = false;
      }
      collectStats(node->left, stats);
      collectStats(node->right, stats);
    }
  }

  NodeStateHighlight::Value resolveHighlight(
      const AVLNode *node,
      const vector<pair<int, NodeStateHighlight::Value> > &highlights) const {
    for (size_t i = 0; i < highlights.size(); ++i) {
      if (highlights[i].first == node->id) {
        return highlights[i].second;
      }
    }
    if (node->active) {
      return NodeStateHighlight::NORMAL;
    } else {
      return NodeStateHighlight::INACTIVE;
    }
  }

  void collectSnapshot(
      const AVLNode *node,
      const vector<pair<int, NodeStateHighlight::Value> > &highlights,
      vector<SnapshotNode> &out) const {
    if (node != NULL) {
      int pId = -1;
      int lId = -1;
      int rId = -1;
      if (node->parent != NULL) {
        pId = node->parent->id;
      }
      if (node->left != NULL) {
        lId = node->left->id;
      }
      if (node->right != NULL) {
        rId = node->right->id;
      }
      out.push_back(SnapshotNode(node->id, node->value, node->height,
                                 node->balanceFactor, node->active, pId, lId,
                                 rId, resolveHighlight(node, highlights)));
      collectSnapshot(node->left, highlights, out);
      collectSnapshot(node->right, highlights, out);
    }
  }

public:
  AVLTree() : root(NULL), nextNodeId(1) {}

  ~AVLTree() { clear(); }

  void clear() {
    destroySubtree(root);
    root = NULL;
    nextNodeId = 1;
  }

  bool isEmpty() const { return root == NULL; }

  int getNextNodeId() const { return nextNodeId; }

  bool verifyAVLInvariants() const {
    int h = 0;
    return verifySubtreeInvariants(root, NULL, false, 0.0, false, 0.0, h);
  }

  // Utilidad temporal de pruebas de Etapa 3 para verificar duplicados inactivos
  // y preservacion de estado/id durante rotaciones (en Etapa 5 se implementan
  // deactivateNode/deactivateSubtree/reactivateNode/reactivateSubtree).
  bool setActiveFlagForTesting(double value, bool activeFlag) {
    AVLNode *node = findNodeInternal(normalizeDouble(value));
    if (node == NULL) {
      return false;
    } else {
      node->active = activeFlag;
      return true;
    }
  }

  OperationReport insert(double value) {
    OperationReport report;
    report.operationName = "INSERTAR";
    report.finalRotation = RotationType::NONE;

    if (!isFiniteDouble(value)) {
      report.success = false;
      report.message = "Valor no finito rechazado: ingrese un numero valido.";
      report.statsAfter = getStats();
      return report;
    }

    value = normalizeDouble(value);
    int stepIdx = 1;
    vector<pair<int, NodeStateHighlight::Value> > emptyHl;

    if (root == NULL) {
      root = new AVLNode(nextNodeId++, value, NULL);
      vector<pair<int, NodeStateHighlight::Value> > hl;
      hl.push_back(make_pair(root->id, NodeStateHighlight::INSERTED));
      appendStep(report, stepIdx, "Raiz creada",
                 "Arbol vacio: se inserta " + formatForDisplay(value) +
                     " como nodo raiz (ID " +
                     formatForDisplay(static_cast<double>(root->id)) + ").",
                 RotationType::NONE, -1, hl);
      report.success = true;
      report.message =
          "Valor " + formatForDisplay(value) + " insertado como raiz.";
      report.statsAfter = getStats();
      return report;
    }

    appendStep(report, stepIdx, "Estado inicial",
               "Iniciando insercion del valor " + formatForDisplay(value) + ".",
               RotationType::NONE, -1, emptyHl);

    AVLNode *current = root;
    AVLNode *parentNode = NULL;
    AVLNode *duplicateNode = NULL;
    AVLNode *blockedAncestor = NULL;
    bool stopDescent = false;

    while (current != NULL && !stopDescent) {
      parentNode = current;
      if (value == current->value) {
        duplicateNode = current;
        stopDescent = true;
      } else {
        if (!current->active && blockedAncestor == NULL) {
          blockedAncestor = current;
        }
        vector<pair<int, NodeStateHighlight::Value> > visitHl;
        visitHl.push_back(make_pair(current->id, NodeStateHighlight::VISIT));
        if (value < current->value) {
          appendStep(report, stepIdx, "Descendiendo a la izquierda",
                     formatForDisplay(value) + " < " +
                         formatForDisplay(current->value) +
                         ": bajar por subarbol izquierdo.",
                     RotationType::NONE, -1, visitHl);
          current = current->left;
        } else {
          appendStep(report, stepIdx, "Descendiendo a la derecha",
                     formatForDisplay(value) + " > " +
                         formatForDisplay(current->value) +
                         ": bajar por subarbol derecho.",
                     RotationType::NONE, -1, visitHl);
          current = current->right;
        }
      }
    }

    if (duplicateNode != NULL) {
      vector<pair<int, NodeStateHighlight::Value> > dupHl;
      dupHl.push_back(make_pair(duplicateNode->id, NodeStateHighlight::TARGET));
      string statusLabel = "Activo";
      if (!duplicateNode->active) {
        statusLabel = "Inactivo";
      }
      string msg = "Insercion rechazada: el valor " + formatForDisplay(value) +
                   " ya existe en el arbol (ID " +
                   formatForDisplay(static_cast<double>(duplicateNode->id)) +
                   ", estado: " + statusLabel + ").";
      appendStep(report, stepIdx, "Valor duplicado rechazado", msg,
                 RotationType::NONE, -1, dupHl);
      report.success = false;
      report.message = msg;
      report.statsAfter = getStats();
      return report;
    }

    if (blockedAncestor != NULL) {
      vector<pair<int, NodeStateHighlight::Value> > blkHl;
      blkHl.push_back(
          make_pair(blockedAncestor->id, NodeStateHighlight::INACTIVE));
      string msg = "Insercion rechazada: la rama esta bloqueada por el "
                   "ancestro inactivo " +
                   formatForDisplay(blockedAncestor->value) + ".";
      appendStep(report, stepIdx, "Rama bloqueada por ancestro inactivo", msg,
                 RotationType::NONE, -1, blkHl);
      report.success = false;
      report.message = msg;
      report.statsAfter = getStats();
      return report;
    }

    AVLNode *created = new AVLNode(nextNodeId++, value, parentNode);
    if (value < parentNode->value) {
      parentNode->left = created;
    } else {
      parentNode->right = created;
    }

    vector<pair<int, NodeStateHighlight::Value> > insHl;
    insHl.push_back(make_pair(created->id, NodeStateHighlight::INSERTED));
    appendStep(report, stepIdx, "Nodo insertado",
               "Se inserto el nodo " + formatForDisplay(value) + " (ID " +
                   formatForDisplay(static_cast<double>(created->id)) +
                   ") como hijo de " + formatForDisplay(parentNode->value) +
                   ".",
               RotationType::NONE, -1, insHl);

    rebalanceUpward(parentNode, report, stepIdx);

    appendStep(report, stepIdx, "Operacion completada",
               "Insercion de " + formatForDisplay(value) +
                   " finalizada con arbol AVL equilibrado.",
               report.finalRotation, -1, emptyHl);

    report.success = true;
    report.message =
        "Valor " + formatForDisplay(value) + " insertado correctamente.";
    report.statsAfter = getStats();
    return report;
  }

  OperationReport remove(double value) {
    OperationReport report;
    report.operationName = "ELIMINAR";
    report.finalRotation = RotationType::NONE;

    if (!isFiniteDouble(value)) {
      report.success = false;
      report.message = "Valor no finito rechazado: ingrese un numero valido.";
      report.statsAfter = getStats();
      return report;
    }

    value = normalizeDouble(value);
    int stepIdx = 1;
    vector<pair<int, NodeStateHighlight::Value> > emptyHl;

    if (root == NULL) {
      report.success = false;
      report.message = "El arbol esta vacio; no se puede eliminar " +
                       formatForDisplay(value) + ".";
      appendStep(report, stepIdx, "Arbol vacio", report.message,
                 RotationType::NONE, -1, emptyHl);
      report.statsAfter = getStats();
      return report;
    }

    appendStep(report, stepIdx, "Estado inicial",
               "Iniciando eliminacion del valor " + formatForDisplay(value) +
                   ".",
               RotationType::NONE, -1, emptyHl);

    AVLNode *current = root;
    AVLNode *target = NULL;
    bool keepSearching = true;

    while (current != NULL && keepSearching) {
      if (value == current->value) {
        target = current;
        keepSearching = false;
      } else {
        vector<pair<int, NodeStateHighlight::Value> > visitHl;
        visitHl.push_back(make_pair(current->id, NodeStateHighlight::VISIT));
        if (value < current->value) {
          appendStep(report, stepIdx, "Buscando en subarbol izquierdo",
                     formatForDisplay(value) + " < " +
                         formatForDisplay(current->value) +
                         ": bajar por subarbol izquierdo.",
                     RotationType::NONE, -1, visitHl);
          current = current->left;
        } else {
          appendStep(report, stepIdx, "Buscando en subarbol derecho",
                     formatForDisplay(value) + " > " +
                         formatForDisplay(current->value) +
                         ": bajar por subarbol derecho.",
                     RotationType::NONE, -1, visitHl);
          current = current->right;
        }
      }
    }

    if (target == NULL) {
      string msg = "Eliminacion fallida: el valor " + formatForDisplay(value) +
                   " no existe en el arbol.";
      appendStep(report, stepIdx, "Valor no encontrado", msg,
                 RotationType::NONE, -1, emptyHl);
      report.success = false;
      report.message = msg;
      report.statsAfter = getStats();
      return report;
    }

    if (isNodeBlockedInternal(target)) {
      vector<pair<int, NodeStateHighlight::Value> > blkHl;
      blkHl.push_back(make_pair(target->id, NodeStateHighlight::INACTIVE));
      string msg = "Eliminacion rechazada: el nodo " + formatForDisplay(value) +
                   " esta desactivado o pertenece a una rama bloqueada por un "
                   "ancestro inactivo.";
      appendStep(report, stepIdx, "Eliminacion bloqueada por desactivacion",
                 msg, RotationType::NONE, -1, blkHl);
      report.success = false;
      report.message = msg;
      report.statsAfter = getStats();
      return report;
    }

    AVLNode *rebalanceStart = NULL;

    if (target->left != NULL && target->right != NULL) {
      AVLNode *succ = findMin(target->right);
      if (isNodeBlockedInternal(succ)) {
        vector<pair<int, NodeStateHighlight::Value> > blkHl;
        blkHl.push_back(make_pair(target->id, NodeStateHighlight::TARGET));
        blkHl.push_back(make_pair(succ->id, NodeStateHighlight::INACTIVE));
        string msg = "Eliminacion rechazada: el sucesor inorden (" +
                     formatForDisplay(succ->value) +
                     ") se encuentra desactivado o bloqueado.";
        appendStep(report, stepIdx, "Sucesor inorden bloqueado", msg,
                   RotationType::NONE, -1, blkHl);
        report.success = false;
        report.message = msg;
        report.statsAfter = getStats();
        return report;
      }

      vector<pair<int, NodeStateHighlight::Value> > pairHl;
      pairHl.push_back(make_pair(target->id, NodeStateHighlight::DELETED));
      pairHl.push_back(make_pair(succ->id, NodeStateHighlight::PIVOT));
      appendStep(report, stepIdx, "Sucesor inorden identificado",
                 "El nodo " + formatForDisplay(target->value) +
                     " tiene dos hijos. Su sucesor inorden es " +
                     formatForDisplay(succ->value) + " (ID " +
                     formatForDisplay(static_cast<double>(succ->id)) +
                     "), quien ocupara su lugar conservando su identidad.",
                 RotationType::NONE, -1, pairHl);

      int succId = succ->id;
      double succVal = succ->value;
      replaceNodeWithSuccessor(target, succ, rebalanceStart);
      delete target;
      target = NULL;

      vector<pair<int, NodeStateHighlight::Value> > movedHl;
      movedHl.push_back(make_pair(succId, NodeStateHighlight::PIVOT));
      appendStep(report, stepIdx, "Reemplazo por sucesor completado",
                 "El sucesor " + formatForDisplay(succVal) + " (ID " +
                     formatForDisplay(static_cast<double>(succId)) +
                     ") reemplazo al nodo eliminado.",
                 RotationType::NONE, -1, movedHl);
    } else {
      vector<pair<int, NodeStateHighlight::Value> > delHl;
      delHl.push_back(make_pair(target->id, NodeStateHighlight::DELETED));
      appendStep(report, stepIdx, "Nodo localizado para eliminar",
                 "Se eliminara el nodo " + formatForDisplay(target->value) +
                     " (ID " +
                     formatForDisplay(static_cast<double>(target->id)) + ").",
                 RotationType::NONE, -1, delHl);

      AVLNode *child = NULL;
      if (target->left != NULL) {
        child = target->left;
      } else {
        child = target->right;
      }

      AVLNode *targetParent = target->parent;
      rebalanceStart = targetParent;

      if (targetParent == NULL) {
        root = child;
      } else if (targetParent->left == target) {
        targetParent->left = child;
      } else {
        targetParent->right = child;
      }

      if (child != NULL) {
        child->parent = targetParent;
      }

      delete target;
      target = NULL;

      appendStep(report, stepIdx, "Nodo desconectado",
                 "El nodo " + formatForDisplay(value) +
                     " fue removido del arbol. Verificando equilibrio.",
                 RotationType::NONE, -1, emptyHl);
    }

    rebalanceUpward(rebalanceStart, report, stepIdx);

    appendStep(report, stepIdx, "Operacion completada",
               "Eliminacion de " + formatForDisplay(value) +
                   " finalizada con arbol AVL equilibrado.",
               report.finalRotation, -1, emptyHl);

    report.success = true;
    report.message =
        "Valor " + formatForDisplay(value) + " eliminado correctamente.";
    report.statsAfter = getStats();
    return report;
  }

  NodeQueryResult queryNode(double value) const {
    NodeQueryResult result;
    if (!isFiniteDouble(value)) {
      result.found = false;
      result.message = "Valor no finito rechazado (NaN o infinito).";
      return result;
    }

    value = normalizeDouble(value);
    const AVLNode *node = findNodeInternal(value);
    if (node == NULL) {
      result.found = false;
      result.message =
          "El valor " + formatForDisplay(value) + " no existe en el arbol.";
      return result;
    }

    result.found = true;
    result.id = node->id;
    result.value = node->value;
    result.active = node->active;
    result.blockedByAncestor = hasInactiveAncestor(node);
    result.operationallyBlocked = (!node->active || result.blockedByAncestor);
    result.height = node->height;
    result.balanceFactor = node->balanceFactor;

    int d = 0;
    const AVLNode *p = node->parent;
    while (p != NULL) {
      ++d;
      p = p->parent;
    }
    result.depth = d;

    if (node->parent != NULL) {
      result.hasParent = true;
      result.parentValue = node->parent->value;
      result.parentId = node->parent->id;
    }
    if (node->left != NULL) {
      result.hasLeft = true;
      result.leftValue = node->left->value;
      result.leftId = node->left->id;
    }
    if (node->right != NULL) {
      result.hasRight = true;
      result.rightValue = node->right->value;
      result.rightId = node->right->id;
    }

    result.message = "Consulta exitosa del nodo " +
                     formatForStorage(node->value) + " (ID " +
                     formatForDisplay(static_cast<double>(node->id)) + ").";
    return result;
  }

  OperationReport deactivateNode(double value) {
    OperationReport report;
    report.operationName = "DESACTIVAR NODO";
    report.finalRotation = RotationType::NONE;

    if (!isFiniteDouble(value)) {
      report.success = false;
      report.message = "Valor no finito rechazado: ingrese un numero valido.";
      report.statsAfter = getStats();
      return report;
    }

    value = normalizeDouble(value);
    int stepIdx = 1;
    vector<pair<int, NodeStateHighlight::Value> > emptyHl;

    AVLNode *target = findNodeInternal(value);
    if (target == NULL) {
      report.success = false;
      report.message = "Desactivacion fallida: el valor " +
                       formatForDisplay(value) + " no existe en el arbol.";
      appendStep(report, stepIdx, "Valor no encontrado", report.message,
                 RotationType::NONE, -1, emptyHl);
      report.statsAfter = getStats();
      return report;
    }

    target->active = false;
    vector<pair<int, NodeStateHighlight::Value> > hl;
    hl.push_back(make_pair(target->id, NodeStateHighlight::INACTIVE));
    string msg = "Nodo " + formatForDisplay(target->value) + " (ID " +
                 formatForDisplay(static_cast<double>(target->id)) +
                 ") desactivado individualmente (active = false).";
    appendStep(report, stepIdx, "Nodo desactivado", msg, RotationType::NONE, -1,
               hl);

    report.success = true;
    report.message = msg;
    report.statsAfter = getStats();
    return report;
  }

  OperationReport deactivateSubtree(double value) {
    OperationReport report;
    report.operationName = "DESACTIVAR SUBARBOL";
    report.finalRotation = RotationType::NONE;

    if (!isFiniteDouble(value)) {
      report.success = false;
      report.message = "Valor no finito rechazado: ingrese un numero valido.";
      report.statsAfter = getStats();
      return report;
    }

    value = normalizeDouble(value);
    int stepIdx = 1;
    vector<pair<int, NodeStateHighlight::Value> > emptyHl;

    AVLNode *target = findNodeInternal(value);
    if (target == NULL) {
      report.success = false;
      report.message = "Desactivacion en cascada fallida: el valor " +
                       formatForDisplay(value) + " no existe en el arbol.";
      appendStep(report, stepIdx, "Valor no encontrado", report.message,
                 RotationType::NONE, -1, emptyHl);
      report.statsAfter = getStats();
      return report;
    }

    vector<pair<int, NodeStateHighlight::Value> > hl;
    int count = 0;
    setSubtreeActiveState(target, false, NodeStateHighlight::INACTIVE, hl,
                          count);

    string msg = "Subarbol enraizado en " + formatForDisplay(target->value) +
                 " desactivado en cascada (" +
                 formatForDisplay(static_cast<double>(count)) +
                 " nodo(s) en estado inactivo).";
    appendStep(report, stepIdx, "Subarbol desactivado en cascada", msg,
               RotationType::NONE, -1, hl);

    report.success = true;
    report.message = msg;
    report.statsAfter = getStats();
    return report;
  }

  OperationReport reactivateNode(double value) {
    OperationReport report;
    report.operationName = "REACTIVAR NODO";
    report.finalRotation = RotationType::NONE;

    if (!isFiniteDouble(value)) {
      report.success = false;
      report.message = "Valor no finito rechazado: ingrese un numero valido.";
      report.statsAfter = getStats();
      return report;
    }

    value = normalizeDouble(value);
    int stepIdx = 1;
    vector<pair<int, NodeStateHighlight::Value> > emptyHl;

    AVLNode *target = findNodeInternal(value);
    if (target == NULL) {
      report.success = false;
      report.message = "Reactivacion fallida: el valor " +
                       formatForDisplay(value) + " no existe en el arbol.";
      appendStep(report, stepIdx, "Valor no encontrado", report.message,
                 RotationType::NONE, -1, emptyHl);
      report.statsAfter = getStats();
      return report;
    }

    target->active = true;
    vector<pair<int, NodeStateHighlight::Value> > hl;
    hl.push_back(make_pair(target->id, NodeStateHighlight::MODIFIED));

    string msg = "Nodo " + formatForDisplay(target->value) + " (ID " +
                 formatForDisplay(static_cast<double>(target->id)) +
                 ") reactivado individualmente (active = true).";
    if (hasInactiveAncestor(target)) {
      msg = msg + " Aviso: continua operativamente bloqueado porque posee al "
                  "menos un ancestro inactivo.";
    }
    appendStep(report, stepIdx, "Nodo reactivado", msg, RotationType::NONE, -1,
               hl);

    report.success = true;
    report.message = msg;
    report.statsAfter = getStats();
    return report;
  }

  OperationReport reactivateSubtree(double value) {
    OperationReport report;
    report.operationName = "REACTIVAR SUBARBOL";
    report.finalRotation = RotationType::NONE;

    if (!isFiniteDouble(value)) {
      report.success = false;
      report.message = "Valor no finito rechazado: ingrese un numero valido.";
      report.statsAfter = getStats();
      return report;
    }

    value = normalizeDouble(value);
    int stepIdx = 1;
    vector<pair<int, NodeStateHighlight::Value> > emptyHl;

    AVLNode *target = findNodeInternal(value);
    if (target == NULL) {
      report.success = false;
      report.message = "Reactivacion en cascada fallida: el valor " +
                       formatForDisplay(value) + " no existe en el arbol.";
      appendStep(report, stepIdx, "Valor no encontrado", report.message,
                 RotationType::NONE, -1, emptyHl);
      report.statsAfter = getStats();
      return report;
    }

    vector<pair<int, NodeStateHighlight::Value> > hl;
    int count = 0;
    setSubtreeActiveState(target, true, NodeStateHighlight::MODIFIED, hl,
                          count);

    string msg = "Subarbol enraizado en " + formatForDisplay(target->value) +
                 " reactivado en cascada (" +
                 formatForDisplay(static_cast<double>(count)) +
                 " nodo(s) en estado active = true).";
    if (hasInactiveAncestor(target)) {
      msg = msg + " Aviso: continua operativamente bloqueado porque posee al "
                  "menos un ancestro inactivo.";
    }
    appendStep(report, stepIdx, "Subarbol reactivado en cascada", msg,
               RotationType::NONE, -1, hl);

    report.success = true;
    report.message = msg;
    report.statsAfter = getStats();
    return report;
  }

  OperationReport modify(double oldVal, double newVal) {
    OperationReport report;
    report.operationName = "MODIFICAR";
    report.finalRotation = RotationType::NONE;

    if (!isFiniteDouble(oldVal) || !isFiniteDouble(newVal)) {
      report.success = false;
      report.message = "Valor no finito rechazado: ingrese un numero valido.";
      report.statsAfter = getStats();
      return report;
    }

    oldVal = normalizeDouble(oldVal);
    newVal = normalizeDouble(newVal);
    int stepIdx = 1;
    vector<pair<int, NodeStateHighlight::Value> > emptyHl;

    if (oldVal == newVal) {
      report.success = false;
      report.message = "El nuevo valor es igual al valor actual (" +
                       formatForDisplay(oldVal) +
                       "); no se realizaron cambios.";
      appendStep(report, stepIdx, "Sin cambios", report.message,
                 RotationType::NONE, -1, emptyHl);
      report.statsAfter = getStats();
      return report;
    }

    AVLNode *oldNode = findNodeInternal(oldVal);
    if (oldNode == NULL) {
      report.success = false;
      report.message = "Modificacion fallida: el valor " +
                       formatForDisplay(oldVal) + " no existe en el arbol.";
      appendStep(report, stepIdx, "Valor no encontrado", report.message,
                 RotationType::NONE, -1, emptyHl);
      report.statsAfter = getStats();
      return report;
    }

    if (isNodeBlockedInternal(oldNode)) {
      vector<pair<int, NodeStateHighlight::Value> > blkHl;
      blkHl.push_back(make_pair(oldNode->id, NodeStateHighlight::INACTIVE));
      report.success = false;
      report.message =
          "Modificacion rechazada: el nodo " + formatForDisplay(oldVal) +
          " esta desactivado o bloqueado por un ancestro inactivo.";
      appendStep(report, stepIdx, "Modificacion bloqueada", report.message,
                 RotationType::NONE, -1, blkHl);
      report.statsAfter = getStats();
      return report;
    }

    if (oldNode->left != NULL && oldNode->right != NULL) {
      AVLNode *succ = findMin(oldNode->right);
      if (isNodeBlockedInternal(succ)) {
        vector<pair<int, NodeStateHighlight::Value> > blkHl;
        blkHl.push_back(make_pair(oldNode->id, NodeStateHighlight::TARGET));
        blkHl.push_back(make_pair(succ->id, NodeStateHighlight::INACTIVE));
        report.success = false;
        report.message = "Modificacion rechazada: el sucesor inorden (" +
                         formatForDisplay(succ->value) +
                         ") requerido para reubicar el nodo esta desactivado.";
        appendStep(report, stepIdx, "Sucesor inorden bloqueado", report.message,
                   RotationType::NONE, -1, blkHl);
        report.statsAfter = getStats();
        return report;
      }
    }

    AVLNode *existingNew = findNodeInternal(newVal);
    if (existingNew != NULL) {
      vector<pair<int, NodeStateHighlight::Value> > dupHl;
      dupHl.push_back(make_pair(existingNew->id, NodeStateHighlight::TARGET));
      string statusLabel = "Activo";
      if (!existingNew->active) {
        statusLabel = "Inactivo";
      }
      report.success = false;
      report.message = "Modificacion rechazada: el nuevo valor " +
                       formatForDisplay(newVal) +
                       " ya existe en el arbol (estado: " + statusLabel + ").";
      appendStep(report, stepIdx, "Nuevo valor duplicado", report.message,
                 RotationType::NONE, -1, dupHl);
      report.statsAfter = getStats();
      return report;
    }

    if (wouldInsertHitInactiveAncestor(newVal)) {
      report.success = false;
      report.message = "Modificacion rechazada: la nueva ubicacion para " +
                       formatForDisplay(newVal) +
                       " recae bajo un ancestro inactivo.";
      appendStep(report, stepIdx, "Destino bloqueado por ancestro inactivo",
                 report.message, RotationType::NONE, -1, emptyHl);
      report.statsAfter = getStats();
      return report;
    }

    OperationReport remRep = remove(oldVal);
    if (!remRep.success) {
      report.success = false;
      report.message =
          "Error al reubicar durante modificacion: " + remRep.message;
      report.statsAfter = getStats();
      return report;
    }

    OperationReport insRep = insert(newVal);
    if (!insRep.success) {
      // Rollback de seguridad en caso imprevisto
      insert(oldVal);
      report.success = false;
      report.message =
          "Error al insertar el nuevo valor durante modificacion: " +
          insRep.message;
      report.statsAfter = getStats();
      return report;
    }

    for (size_t i = 0; i < remRep.steps.size(); ++i) {
      OperationStep s = remRep.steps[i];
      s.stepIndex = stepIdx;
      ++stepIdx;
      s.actionTitle = "[Modificar - Fase 1/2] " + s.actionTitle;
      report.steps.push_back(s);
    }
    for (size_t i = 0; i < insRep.steps.size(); ++i) {
      OperationStep s = insRep.steps[i];
      s.stepIndex = stepIdx;
      ++stepIdx;
      s.actionTitle = "[Modificar - Fase 2/2] " + s.actionTitle;
      report.steps.push_back(s);
    }

    if (insRep.finalRotation != RotationType::NONE) {
      report.finalRotation = insRep.finalRotation;
    } else {
      report.finalRotation = remRep.finalRotation;
    }

    report.success = true;
    report.message = "Valor " + formatForDisplay(oldVal) +
                     " modificado correctamente a " + formatForDisplay(newVal) +
                     ".";
    report.statsAfter = getStats();
    return report;
  }

  // Insercion BST preliminar (soporte de pruebas de Etapa 2; en Etapa 3 se
  // implementa insert() AVL completo con rotaciones LL/RR/LR/RL).
  bool insertPreliminaryBST(double value) {
    value = normalizeDouble(value);
    if (root == NULL) {
      root = new AVLNode(nextNodeId++, value, NULL);
      return true;
    }
    AVLNode *current = root;
    AVLNode *parentNode = NULL;
    while (current != NULL) {
      parentNode = current;
      if (value == current->value) {
        return false;
      } else if (value < current->value) {
        current = current->left;
      } else {
        current = current->right;
      }
    }
    AVLNode *created = new AVLNode(nextNodeId++, value, parentNode);
    if (value < parentNode->value) {
      parentNode->left = created;
    } else {
      parentNode->right = created;
    }
    AVLNode *cursor = parentNode;
    while (cursor != NULL) {
      updateNodeMetrics(cursor);
      cursor = cursor->parent;
    }
    return true;
  }

  vector<SnapshotNode> captureSnapshot(
      const vector<pair<int, NodeStateHighlight::Value> > &highlights) const {
    vector<SnapshotNode> result;
    collectSnapshot(root, highlights, result);
    return result;
  }

  vector<SnapshotNode> captureSnapshot() const {
    vector<pair<int, NodeStateHighlight::Value> > emptyHighlights;
    return captureSnapshot(emptyHighlights);
  }

  OperationReport search(double value) const {
    OperationReport report;
    report.operationName = "BUSCAR";
    report.finalRotation = RotationType::NONE;
    report.statsAfter = getStats();

    if (!isFiniteDouble(value)) {
      report.success = false;
      report.message = "Valor no finito rechazado: ingrese un numero valido.";
      return report;
    }

    value = normalizeDouble(value);

    if (root == NULL) {
      report.success = false;
      report.message = "El arbol esta vacio; no se encontro el valor " +
                       formatForDisplay(value) + ".";
      OperationStep step;
      step.stepIndex = 1;
      step.actionTitle = "Arbol vacio";
      step.explanation = report.message;
      report.steps.push_back(step);
      return report;
    }

    const AVLNode *current = root;
    int stepIdx = 1;
    while (current != NULL) {
      vector<pair<int, NodeStateHighlight::Value> > hl;
      if (value == current->value) {
        hl.push_back(make_pair(current->id, NodeStateHighlight::TARGET));
        OperationStep step;
        step.stepIndex = stepIdx++;
        step.actionTitle = "Nodo encontrado";
        string statusText = " (Inactivo).";
        if (current->active) {
          statusText = " (Activo).";
        }
        step.explanation =
            "Valor " + formatForDisplay(value) + " encontrado en el nodo ID " +
            formatForDisplay(static_cast<double>(current->id)) + statusText;
        step.nodes = captureSnapshot(hl);
        report.steps.push_back(step);
        report.success = true;
        report.message = step.explanation;
        return report;
      }

      hl.push_back(make_pair(current->id, NodeStateHighlight::VISIT));
      OperationStep step;
      step.stepIndex = stepIdx++;
      step.actionTitle = "Comparando nodo";
      if (value < current->value) {
        step.explanation = formatForDisplay(value) + " < " +
                           formatForDisplay(current->value) +
                           ": avanzar hacia el subarbol izquierdo.";
        step.nodes = captureSnapshot(hl);
        report.steps.push_back(step);
        current = current->left;
      } else {
        step.explanation = formatForDisplay(value) + " > " +
                           formatForDisplay(current->value) +
                           ": avanzar hacia el subarbol derecho.";
        step.nodes = captureSnapshot(hl);
        report.steps.push_back(step);
        current = current->right;
      }
    }

    OperationStep notFoundStep;
    notFoundStep.stepIndex = stepIdx;
    notFoundStep.actionTitle = "Valor no encontrado";
    notFoundStep.explanation = "Se alcanzo un enlace nulo; el valor " +
                               formatForDisplay(value) +
                               " no existe en el arbol.";
    notFoundStep.nodes = captureSnapshot();
    report.steps.push_back(notFoundStep);
    report.success = false;
    report.message = notFoundStep.explanation;
    return report;
  }

  vector<TraversalItem> getPreorder() const {
    vector<TraversalItem> out;
    collectPreorder(root, out);
    return out;
  }

  vector<TraversalItem> getInorder() const {
    vector<TraversalItem> out;
    collectInorder(root, out);
    return out;
  }

  vector<TraversalItem> getPostorder() const {
    vector<TraversalItem> out;
    collectPostorder(root, out);
    return out;
  }

  TreeStats getStats() const {
    TreeStats stats;
    stats.treeHeight = getHeight(root);
    stats.isBalanced = true;
    collectStats(root, stats);
    return stats;
  }

  void exportStructure(vector<SerializedNodeRecord> &outRecords,
                       int &outRootIndex, int &outNextId) const {
    outRecords.clear();
    outNextId = nextNodeId;
    if (root == NULL) {
      outRootIndex = -1;
    } else {
      outRootIndex = exportSubtreePreorder(root, outRecords);
    }
  }

  bool loadFromStructure(const vector<SerializedNodeRecord> &records,
                         int rootIndex, int nextId, string &err) {
    if (nextId < 1) {
      err = "NEXT_ID invalido: debe ser un entero >= 1.";
      return false;
    }

    if (records.empty()) {
      if (rootIndex != -1) {
        err = "Archivo inconsistente: arbol vacio debe tener ROOT = -1.";
        return false;
      }
      AVLTree tempEmpty;
      tempEmpty.nextNodeId = nextId;
      swapWith(tempEmpty);
      return true;
    }

    int count = static_cast<int>(records.size());
    if (rootIndex < 0 || rootIndex >= count) {
      err = "Indice ROOT fuera de rango.";
      return false;
    }

    int maxId = 0;
    for (int i = 0; i < count; ++i) {
      const SerializedNodeRecord &rec = records[static_cast<size_t>(i)];
      if (rec.idx != i) {
        err = "Indices de nodos no consecutivos o desordenados en el archivo.";
        return false;
      }
      if (rec.id < 1) {
        err = "ID de nodo invalido (debe ser >= 1).";
        return false;
      }
      if (!isFiniteDouble(rec.value)) {
        err = "El archivo contiene un numero no valido.";
        return false;
      }
      if (rec.leftIdx < -1 || rec.leftIdx >= count || rec.rightIdx < -1 ||
          rec.rightIdx >= count) {
        err = "Indice de hijo izquierdo o derecho fuera de rango.";
        return false;
      }
      if (rec.id > maxId) {
        maxId = rec.id;
      }
      for (int j = 0; j < i; ++j) {
        const SerializedNodeRecord &prev = records[static_cast<size_t>(j)];
        if (prev.id == rec.id) {
          err = "ID de nodo duplicado detectado en archivo.";
          return false;
        }
        if (normalizeDouble(prev.value) == normalizeDouble(rec.value)) {
          err = "Valor numerico duplicado detectado en archivo.";
          return false;
        }
      }
    }

    if (nextId <= maxId) {
      err = "NEXT_ID invalido: debe ser estrictamente mayor al maximo ID "
            "cargado.";
      return false;
    }

    vector<int> visited(static_cast<size_t>(count), 0);
    int visitedCount = 0;
    if (!checkAcyclicDFS(records, rootIndex, visited, visitedCount)) {
      err = "Estructura invalida: se detecto un ciclo o nodo con multiples "
            "padres.";
      return false;
    }
    if (visitedCount != count) {
      err = "Estructura invalida: existen nodos huerfanos o desconectados de "
            "la raiz.";
      return false;
    }

    AVLTree tempTree;
    vector<AVLNode *> createdNodes(static_cast<size_t>(count),
                                   static_cast<AVLNode *>(NULL));
    for (int i = 0; i < count; ++i) {
      const SerializedNodeRecord &rec = records[static_cast<size_t>(i)];
      AVLNode *node = new AVLNode(rec.id, normalizeDouble(rec.value), NULL);
      node->active = rec.active;
      createdNodes[static_cast<size_t>(i)] = node;
    }

    for (int i = 0; i < count; ++i) {
      const SerializedNodeRecord &rec = records[static_cast<size_t>(i)];
      AVLNode *node = createdNodes[static_cast<size_t>(i)];
      if (rec.leftIdx != -1) {
        AVLNode *leftChild = createdNodes[static_cast<size_t>(rec.leftIdx)];
        node->left = leftChild;
        leftChild->parent = node;
      }
      if (rec.rightIdx != -1) {
        AVLNode *rightChild = createdNodes[static_cast<size_t>(rec.rightIdx)];
        node->right = rightChild;
        rightChild->parent = node;
      }
    }

    tempTree.root = createdNodes[static_cast<size_t>(rootIndex)];
    tempTree.nextNodeId = nextId;
    tempTree.recalculateAllMetrics(tempTree.root);

    if (!tempTree.verifyAVLInvariants()) {
      err = "Archivo rechazado: los datos guardados no forman un arbol AVL "
            "valido o equilibrado.";
      return false;
    }

    swapWith(tempTree);
    return true;
  }

private:
  int exportSubtreePreorder(const AVLNode *node,
                            vector<SerializedNodeRecord> &outRecords) const {
    if (node == NULL) {
      return -1;
    }
    int myIndex = static_cast<int>(outRecords.size());
    outRecords.push_back(SerializedNodeRecord(myIndex, node->id, node->value,
                                              node->active, -1, -1));
    int leftIndex = exportSubtreePreorder(node->left, outRecords);
    int rightIndex = exportSubtreePreorder(node->right, outRecords);
    outRecords[static_cast<size_t>(myIndex)].leftIdx = leftIndex;
    outRecords[static_cast<size_t>(myIndex)].rightIdx = rightIndex;
    return myIndex;
  }

  void recalculateAllMetrics(AVLNode *node) {
    if (node != NULL) {
      recalculateAllMetrics(node->left);
      recalculateAllMetrics(node->right);
      updateNodeMetrics(node);
    }
  }

  bool checkAcyclicDFS(const vector<SerializedNodeRecord> &records,
                       int currentIdx, vector<int> &visited,
                       int &visitedCount) const {
    if (currentIdx == -1) {
      return true;
    }
    if (visited[static_cast<size_t>(currentIdx)] != 0) {
      return false;
    }
    visited[static_cast<size_t>(currentIdx)] = 1;
    ++visitedCount;
    const SerializedNodeRecord &rec = records[static_cast<size_t>(currentIdx)];
    bool leftOk = checkAcyclicDFS(records, rec.leftIdx, visited, visitedCount);
    bool rightOk =
        checkAcyclicDFS(records, rec.rightIdx, visited, visitedCount);
    return leftOk && rightOk;
  }

  void swapWith(AVLTree &other) {
    AVLNode *tmpRoot = root;
    root = other.root;
    other.root = tmpRoot;

    int tmpNext = nextNodeId;
    nextNodeId = other.nextNodeId;
    other.nextNodeId = tmpNext;
  }
};

// ============================================================================
// CAPA 3: PERSISTENCIA ESTRUCTURAL .TXT (Etapa 6 - C++98)
// ============================================================================

class PersistenceManager {
private:
  static bool parseIntStrict(const string &token, int &outVal) {
    string trimmed = trimWhitespace(token);
    if (trimmed.empty()) {
      return false;
    }
    errno = 0;
    char *endPtr = NULL;
    long parsed = strtol(trimmed.c_str(), &endPtr, 10);
    if (endPtr == trimmed.c_str() || *endPtr != '\0') {
      return false;
    }
    if (errno == ERANGE || parsed < -2147483647L - 1L || parsed > 2147483647L) {
      return false;
    }
    outVal = static_cast<int>(parsed);
    return true;
  }

public:
  static bool hasValidExtension(const string &path) {
    return hasTxtExtension98(path);
  }

  static bool saveToFile(const AVLTree &tree, const string &path, string &err) {
    if (!hasValidExtension(path)) {
      err = "Extension invalida: solo se permiten archivos .txt.";
      return false;
    }
    ofstream out(path.c_str());
    if (!out.is_open()) {
      err = "No se pudo abrir el archivo para escritura: " + path;
      return false;
    }

    vector<SerializedNodeRecord> records;
    int rootIndex = -1;
    int nextId = 1;
    tree.exportStructure(records, rootIndex, nextId);

    out << "PAA_AVL_STRUCT_V1\n";
    out << "COUNT " << records.size() << "\n";
    out << "ROOT " << rootIndex << "\n";
    out << "NEXT_ID " << nextId << "\n";

    for (size_t i = 0; i < records.size(); ++i) {
      int activeInt = 0;
      if (records[i].active) {
        activeInt = 1;
      }
      out << records[i].idx << " " << records[i].id << " "
          << formatForStorage(records[i].value) << " " << activeInt << " "
          << records[i].leftIdx << " " << records[i].rightIdx << "\n";
    }

    if (out.fail() || out.bad()) {
      err = "Error de escritura al guardar el archivo: " + path;
      out.close();
      return false;
    }

    out.close();
    return true;
  }

  static bool loadFromFile(AVLTree &targetTree, const string &path,
                           string &err) {
    if (!hasValidExtension(path)) {
      err = "Extension invalida: solo se permiten archivos .txt.";
      return false;
    }
    ifstream in(path.c_str());
    if (!in.is_open()) {
      err = "No se pudo abrir el archivo para lectura: " + path;
      return false;
    }

    string line;
    if (!getline(in, line)) {
      err = "Archivo vacio o ilegible.";
      return false;
    }
    if (trimWhitespace(line) != "PAA_AVL_STRUCT_V1") {
      err = "El archivo seleccionado no corresponde al formato valido de este "
            "programa.";
      return false;
    }

    string key;
    string valToken;
    string extraToken;
    int count = 0;
    int rootIndex = -1;
    int nextId = 1;

    // COUNT
    if (!getline(in, line)) {
      err = "Falta la linea COUNT en el archivo.";
      return false;
    }
    {
      istringstream iss(line);
      if (!(iss >> key >> valToken) || (iss >> extraToken) || key != "COUNT" ||
          !parseIntStrict(valToken, count) || count < 0) {
        err = "Formato invalido en la linea COUNT.";
        return false;
      }
    }

    // ROOT
    if (!getline(in, line)) {
      err = "Falta la linea ROOT en el archivo.";
      return false;
    }
    {
      istringstream iss(line);
      if (!(iss >> key >> valToken) || (iss >> extraToken) || key != "ROOT" ||
          !parseIntStrict(valToken, rootIndex)) {
        err = "Formato invalido en la linea ROOT.";
        return false;
      }
    }

    // NEXT_ID
    if (!getline(in, line)) {
      err = "Falta la linea NEXT_ID en el archivo.";
      return false;
    }
    {
      istringstream iss(line);
      if (!(iss >> key >> valToken) || (iss >> extraToken) ||
          key != "NEXT_ID" || !parseIntStrict(valToken, nextId)) {
        err = "Formato invalido en la linea NEXT_ID.";
        return false;
      }
    }

    vector<SerializedNodeRecord> records;
    for (int i = 0; i < count; ++i) {
      if (!getline(in, line)) {
        err = "Archivo truncado: faltan registros de nodos.";
        return false;
      }
      istringstream iss(line);
      string tIdx, tId, tVal, tActive, tLeft, tRight;
      if (!(iss >> tIdx >> tId >> tVal >> tActive >> tLeft >> tRight) ||
          (iss >> extraToken)) {
        err = "Formato invalido en registro de nodo.";
        return false;
      }

      int rIdx = 0;
      int rId = 0;
      double rVal = 0.0;
      int rActiveInt = 0;
      int rLeft = -1;
      int rRight = -1;

      if (!parseIntStrict(tIdx, rIdx) || !parseIntStrict(tId, rId) ||
          !parseNumericInput(tVal, rVal) ||
          !parseIntStrict(tActive, rActiveInt) ||
          !parseIntStrict(tLeft, rLeft) || !parseIntStrict(tRight, rRight)) {
        err = "Datos numericos invalidos en registro de nodo.";
        return false;
      }
      if (rActiveInt != 0 && rActiveInt != 1) {
        err = "Campo active invalido (solo se permite 0 o 1).";
        return false;
      }

      bool rActive = (rActiveInt == 1);
      records.push_back(
          SerializedNodeRecord(rIdx, rId, rVal, rActive, rLeft, rRight));
    }

    // Verificar que no existan lineas con datos inesperados al final
    while (getline(in, line)) {
      if (!trimWhitespace(line).empty()) {
        err = "Contenido inesperado al final del archivo.";
        return false;
      }
    }

    in.close();
    return targetTree.loadFromStructure(records, rootIndex, nextId, err);
  }
};

// ============================================================================
// CAPA 4: LAYOUT Y RENDERIZADO EN CONSOLA (Etapa 7 - C++98 con gotoxy)
// ============================================================================

struct ConsolePalette {
  enum Value {
    NORMAL = 0xF0,     // Negro sobre blanco brillante
    HEADER = 0x1F,     // Blanco brillante sobre azul oscuro
    MENU = 0x70,       // Negro sobre gris claro
    ACCENT = 0xF1,     // Azul oscuro sobre blanco
    VISIT = 0xF9,      // Azul intenso sobre blanco
    TARGET = 0xF2,     // Verde oscuro sobre blanco
    UNBALANCED = 0xFC, // Rojo intenso sobre blanco
    PIVOT = 0xF5,      // Purpura sobre blanco
    INACTIVE = 0xF8,   // Gris sobre blanco
    CONNECTOR = 0xF8,  // Conectores discretos sobre blanco
    WARNING = 0xF4     // Rojo oscuro sobre blanco
  };
};

struct ConsoleCell {
  string glyph;
  WORD color;

  ConsoleCell()
      : glyph(" "), color(static_cast<WORD>(ConsolePalette::NORMAL)) {}
  ConsoleCell(const string &g, WORD c) : glyph(g), color(c) {}
};

struct ConsoleNodeLayout {
  int snapshotIdx;
  string label;
  int labelWidth;
  int subtreeWidth;
  int centerCol;
  int row;
  int leftChildIdx;
  int rightChildIdx;

  ConsoleNodeLayout()
      : snapshotIdx(-1), label(""), labelWidth(0), subtreeWidth(0),
        centerCol(0), row(0), leftChildIdx(-1), rightChildIdx(-1) {}
};

struct ConsoleTreeCanvas {
  int width;
  int height;
  int rootCenterCol;
  bool compactUsed;
  int gapUsed;
  vector<vector<ConsoleCell> > grid;
  vector<ConsoleNodeLayout> nodeLayouts;

  ConsoleTreeCanvas()
      : width(0), height(0), rootCenterCol(0), compactUsed(false), gapUsed(3),
        grid(), nodeLayouts() {}
};

string intToString98(int value) {
  ostringstream oss;
  oss << value;
  return oss.str();
}

string rotationTypeToString(RotationType::Value rot) {
  if (rot == RotationType::LL) {
    return "LL (Simple Derecha)";
  } else if (rot == RotationType::RR) {
    return "RR (Simple Izquierda)";
  } else if (rot == RotationType::LR) {
    return "LR (Doble Izq-Der)";
  } else if (rot == RotationType::RL) {
    return "RL (Doble Der-Izq)";
  } else {
    return "NINGUNA";
  }
}

WORD highlightToConsoleColor(NodeStateHighlight::Value hl, bool active) {
  if (hl == NodeStateHighlight::UNBALANCED ||
      hl == NodeStateHighlight::DELETED) {
    return static_cast<WORD>(ConsolePalette::UNBALANCED);
  } else if (hl == NodeStateHighlight::PIVOT) {
    return static_cast<WORD>(ConsolePalette::PIVOT);
  } else if (hl == NodeStateHighlight::TARGET ||
             hl == NodeStateHighlight::INSERTED ||
             hl == NodeStateHighlight::MODIFIED) {
    return static_cast<WORD>(ConsolePalette::TARGET);
  } else if (hl == NodeStateHighlight::VISIT) {
    return static_cast<WORD>(ConsolePalette::VISIT);
  } else if (hl == NodeStateHighlight::INACTIVE || !active) {
    return static_cast<WORD>(ConsolePalette::INACTIVE);
  } else {
    return static_cast<WORD>(ConsolePalette::NORMAL);
  }
}

class ConsoleLayoutEngine {
private:
  static int findLayoutIdxById(const vector<SnapshotNode> &nodes, int id) {
    if (id < 0) {
      return -1;
    }
    int found = -1;
    for (size_t i = 0; i < nodes.size(); ++i) {
      if (nodes[i].id == id && found == -1) {
        found = static_cast<int>(i);
      }
    }
    return found;
  }

  static string buildNodeLabel(const SnapshotNode &node, bool compactMode) {
    string valStr;
    if (compactMode) {
      valStr = formatForDisplay(node.value, 8);
    } else {
      valStr = formatForDisplay(node.value, 10) + "(" +
               intToString98(node.balanceFactor) + ")";
    }
    if (!node.active) {
      valStr = valStr + "*";
    }
    return valStr;
  }

  static int computeSubtreeWidths(int idx, int gap,
                                  vector<ConsoleNodeLayout> &layouts, int depth,
                                  int &maxDepth) {
    if (idx < 0) {
      return 0;
    }
    if (depth > maxDepth) {
      maxDepth = depth;
    }
    ConsoleNodeLayout &cur = layouts[static_cast<size_t>(idx)];
    int leftW = computeSubtreeWidths(cur.leftChildIdx, gap, layouts, depth + 1,
                                     maxDepth);
    int rightW = computeSubtreeWidths(cur.rightChildIdx, gap, layouts,
                                      depth + 1, maxDepth);

    int childrenSpan = 0;
    if (leftW > 0 && rightW > 0) {
      childrenSpan = leftW + gap + rightW;
    } else if (leftW > 0) {
      childrenSpan = leftW + gap;
    } else if (rightW > 0) {
      childrenSpan = rightW + gap;
    }

    cur.subtreeWidth = std::max(cur.labelWidth, childrenSpan);
    return cur.subtreeWidth;
  }

  static void assignCoordinates(int idx, int leftCol, int depth, int gap,
                                vector<ConsoleNodeLayout> &layouts) {
    if (idx >= 0) {
      ConsoleNodeLayout &cur = layouts[static_cast<size_t>(idx)];
      cur.row = depth * 3;

      int leftIdx = cur.leftChildIdx;
      int rightIdx = cur.rightChildIdx;
      int leftW = 0;
      int rightW = 0;
      if (leftIdx >= 0) {
        leftW = layouts[static_cast<size_t>(leftIdx)].subtreeWidth;
      }
      if (rightIdx >= 0) {
        rightW = layouts[static_cast<size_t>(rightIdx)].subtreeWidth;
      }

      if (leftIdx >= 0 && rightIdx >= 0) {
        int childrenSpan = leftW + gap + rightW;
        int startChildren = leftCol + (cur.subtreeWidth - childrenSpan) / 2;
        assignCoordinates(leftIdx, startChildren, depth + 1, gap, layouts);
        assignCoordinates(rightIdx, startChildren + leftW + gap, depth + 1, gap,
                          layouts);
        int lc = layouts[static_cast<size_t>(leftIdx)].centerCol;
        int rc = layouts[static_cast<size_t>(rightIdx)].centerCol;
        cur.centerCol = (lc + rc) / 2;
      } else if (leftIdx >= 0) {
        int childrenSpan = leftW + gap;
        int startChildren = leftCol + (cur.subtreeWidth - childrenSpan) / 2;
        assignCoordinates(leftIdx, startChildren, depth + 1, gap, layouts);
        int lc = layouts[static_cast<size_t>(leftIdx)].centerCol;
        cur.centerCol = std::max(lc + 1, leftCol + cur.subtreeWidth / 2);
      } else if (rightIdx >= 0) {
        int childrenSpan = rightW + gap;
        int startChildren = leftCol + (cur.subtreeWidth - childrenSpan) / 2;
        assignCoordinates(rightIdx, startChildren + gap, depth + 1, gap,
                          layouts);
        int rc = layouts[static_cast<size_t>(rightIdx)].centerCol;
        cur.centerCol = std::min(rc - 1, leftCol + cur.subtreeWidth / 2);
      } else {
        cur.centerCol = leftCol + cur.subtreeWidth / 2;
      }

      // Asegurar que la etiqueta no se salga a la izquierda del lienzo
      int halfL = cur.labelWidth / 2;
      if (cur.centerCol < halfL) {
        cur.centerCol = halfL;
      }
    }
  }

  static void putCell(ConsoleTreeCanvas &canvas, int row, int col,
                      const string &glyph, WORD color) {
    if (row >= 0 && row < canvas.height && col >= 0 && col < canvas.width) {
      canvas.grid[static_cast<size_t>(row)][static_cast<size_t>(col)] =
          ConsoleCell(glyph, color);
    }
  }

  static ConsoleTreeCanvas buildWithParams(const vector<SnapshotNode> &nodes,
                                           bool compactMode, int gap,
                                           bool useUnicode) {
    ConsoleTreeCanvas canvas;
    canvas.compactUsed = compactMode;
    canvas.gapUsed = gap;

    if (nodes.empty()) {
      return canvas;
    }

    canvas.nodeLayouts.resize(nodes.size());
    int rootIdx = -1;
    for (size_t i = 0; i < nodes.size(); ++i) {
      ConsoleNodeLayout &lay = canvas.nodeLayouts[i];
      lay.snapshotIdx = static_cast<int>(i);
      lay.label = buildNodeLabel(nodes[i], compactMode);
      lay.labelWidth = static_cast<int>(lay.label.size());
      lay.leftChildIdx = findLayoutIdxById(nodes, nodes[i].leftId);
      lay.rightChildIdx = findLayoutIdxById(nodes, nodes[i].rightId);
      if (nodes[i].parentId == -1 && rootIdx == -1) {
        rootIdx = static_cast<int>(i);
      }
    }

    if (rootIdx < 0) {
      return canvas;
    }

    int maxDepth = 0;
    int totalWidth =
        computeSubtreeWidths(rootIdx, gap, canvas.nodeLayouts, 0, maxDepth);
    assignCoordinates(rootIdx, 1, 0, gap, canvas.nodeLayouts);

    int maxColUsed = totalWidth + 2;
    for (size_t i = 0; i < canvas.nodeLayouts.size(); ++i) {
      int endCol = canvas.nodeLayouts[i].centerCol +
                   (canvas.nodeLayouts[i].labelWidth -
                    canvas.nodeLayouts[i].labelWidth / 2) +
                   2;
      if (endCol > maxColUsed) {
        maxColUsed = endCol;
      }
    }

    canvas.width = maxColUsed;
    canvas.height = maxDepth * 3 + 1;
    canvas.rootCenterCol =
        canvas.nodeLayouts[static_cast<size_t>(rootIdx)].centerCol;
    canvas.grid.assign(
        static_cast<size_t>(canvas.height),
        vector<ConsoleCell>(static_cast<size_t>(canvas.width), ConsoleCell()));

    string gVert = "|";
    string gHoriz = "-";
    string gLeftCorner = "+";
    string gRightCorner = "+";
    string gTeeUp = "+";
    if (useUnicode) {
      gVert = "\xE2\x94\x82";        // │
      gHoriz = "\xE2\x94\x80";       // ─
      gLeftCorner = "\xE2\x94\x8C";  // ┌
      gRightCorner = "\xE2\x94\x90"; // ┐
      gTeeUp = "\xE2\x94\xB4";       // ┴
    }

    WORD connColor = static_cast<WORD>(ConsolePalette::CONNECTOR);

    // 1. Dibujar conectores alineados exactamente al centro de padre e hijos
    for (size_t i = 0; i < canvas.nodeLayouts.size(); ++i) {
      const ConsoleNodeLayout &parentLay = canvas.nodeLayouts[i];
      int pCol = parentLay.centerCol;
      int branchRow = parentLay.row + 1;
      int dropRow = parentLay.row + 2;

      bool hasLeft = (parentLay.leftChildIdx >= 0);
      bool hasRight = (parentLay.rightChildIdx >= 0);

      if (hasLeft || hasRight) {
        int leftCol = pCol;
        int rightCol = pCol;
        if (hasLeft) {
          leftCol =
              canvas.nodeLayouts[static_cast<size_t>(parentLay.leftChildIdx)]
                  .centerCol;
        }
        if (hasRight) {
          rightCol =
              canvas.nodeLayouts[static_cast<size_t>(parentLay.rightChildIdx)]
                  .centerCol;
        }

        int spanMin = std::min(pCol, leftCol);
        int spanMax = std::max(pCol, rightCol);
        for (int c = spanMin; c <= spanMax; ++c) {
          putCell(canvas, branchRow, c, gHoriz, connColor);
        }

        if (hasLeft) {
          putCell(canvas, branchRow, leftCol, gLeftCorner, connColor);
          putCell(canvas, dropRow, leftCol, gVert, connColor);
        }
        if (hasRight) {
          putCell(canvas, branchRow, rightCol, gRightCorner, connColor);
          putCell(canvas, dropRow, rightCol, gVert, connColor);
        }

        if (hasLeft && hasRight) {
          putCell(canvas, branchRow, pCol, gTeeUp, connColor);
        } else if (pCol == leftCol || pCol == rightCol) {
          putCell(canvas, branchRow, pCol, gVert, connColor);
        } else {
          putCell(canvas, branchRow, pCol, gTeeUp, connColor);
        }
      }
    }

    // 2. Dibujar etiquetas de nodos centradas en centerCol
    for (size_t i = 0; i < canvas.nodeLayouts.size(); ++i) {
      const ConsoleNodeLayout &lay = canvas.nodeLayouts[i];
      const SnapshotNode &sn = nodes[static_cast<size_t>(lay.snapshotIdx)];
      WORD nodeColor = highlightToConsoleColor(sn.highlight, sn.active);
      int startCol = lay.centerCol - lay.labelWidth / 2;
      for (int k = 0; k < lay.labelWidth; ++k) {
        string ch(1, lay.label[static_cast<size_t>(k)]);
        putCell(canvas, lay.row, startCol + k, ch, nodeColor);
      }
    }

    return canvas;
  }

public:
  static ConsoleTreeCanvas
  computeConsoleTreeLayout(const vector<SnapshotNode> &nodes, int viewportWidth,
                           bool useUnicode) {
    // Nivel 0: etiqueta completa con gap = 3
    ConsoleTreeCanvas c = buildWithParams(nodes, false, 3, useUnicode);
    if (c.width > viewportWidth) {
      // Nivel 1a: comprimir gap a 1 manteniendo FE
      ConsoleTreeCanvas c1 = buildWithParams(nodes, false, 1, useUnicode);
      if (c1.width <= viewportWidth) {
        c = c1;
      } else {
        // Nivel 1b: etiqueta compacta (sin FE) con gap = 1
        c = buildWithParams(nodes, true, 1, useUnicode);
      }
    }
    return c;
  }
};

class ConsoleRenderer {
private:
  static void setColor(WORD attr) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), attr);
  }

  static void clearLineAt(SHORT row, SHORT cols, WORD attr) {
    gotoxy(0, row);
    setColor(attr);
    string blanks(static_cast<size_t>(cols), ' ');
    cout << blanks;
  }

  static string fitText(const string &text, int maxCols) {
    if (maxCols <= 0) {
      return "";
    }
    size_t limit = static_cast<size_t>(maxCols);
    if (text.size() <= limit) {
      return text;
    } else if (limit <= 3) {
      return text.substr(0, limit);
    } else {
      return text.substr(0, limit - 3) + "...";
    }
  }

  static string formatTraversalLine(const string &prefix,
                                    const vector<TraversalItem> &items,
                                    int maxCols) {
    string line = prefix;
    if (items.empty()) {
      line = line + "(vacio)";
    } else {
      for (size_t i = 0; i < items.size(); ++i) {
        if (i > 0) {
          line = line + ", ";
        }
        line = line + formatForDisplay(items[i].value, 10);
        if (!items[i].active) {
          line = line + "[X]";
        }
      }
    }
    return fitText(line, maxCols);
  }

  static int findSnapshotIdxById(const vector<SnapshotNode> &nodes, int id) {
    if (id < 0) {
      return -1;
    }
    int found = -1;
    for (size_t i = 0; i < nodes.size(); ++i) {
      if (nodes[i].id == id && found == -1) {
        found = static_cast<int>(i);
      }
    }
    return found;
  }

  static int findSnapshotRootIdx(const vector<SnapshotNode> &nodes) {
    int found = -1;
    for (size_t i = 0; i < nodes.size(); ++i) {
      if (nodes[i].parentId == -1 && found == -1) {
        found = static_cast<int>(i);
      }
    }
    return found;
  }

  static void collectSnapshotPreorder(const vector<SnapshotNode> &nodes,
                                      int idx, vector<TraversalItem> &out) {
    if (idx >= 0) {
      const SnapshotNode &sn = nodes[static_cast<size_t>(idx)];
      out.push_back(TraversalItem(sn.id, sn.value, sn.active));
      collectSnapshotPreorder(nodes, findSnapshotIdxById(nodes, sn.leftId),
                              out);
      collectSnapshotPreorder(nodes, findSnapshotIdxById(nodes, sn.rightId),
                              out);
    }
  }

  static void collectSnapshotInorder(const vector<SnapshotNode> &nodes, int idx,
                                     vector<TraversalItem> &out) {
    if (idx >= 0) {
      const SnapshotNode &sn = nodes[static_cast<size_t>(idx)];
      collectSnapshotInorder(nodes, findSnapshotIdxById(nodes, sn.leftId), out);
      out.push_back(TraversalItem(sn.id, sn.value, sn.active));
      collectSnapshotInorder(nodes, findSnapshotIdxById(nodes, sn.rightId),
                             out);
    }
  }

  static void collectSnapshotPostorder(const vector<SnapshotNode> &nodes,
                                       int idx, vector<TraversalItem> &out) {
    if (idx >= 0) {
      const SnapshotNode &sn = nodes[static_cast<size_t>(idx)];
      collectSnapshotPostorder(nodes, findSnapshotIdxById(nodes, sn.leftId),
                               out);
      collectSnapshotPostorder(nodes, findSnapshotIdxById(nodes, sn.rightId),
                               out);
      out.push_back(TraversalItem(sn.id, sn.value, sn.active));
    }
  }

public:
  static TreeStats computeStatsFromSnapshot(const vector<SnapshotNode> &nodes) {
    TreeStats st;
    st.totalNodes = static_cast<int>(nodes.size());
    st.isBalanced = true;
    st.treeHeight = 0;
    for (size_t i = 0; i < nodes.size(); ++i) {
      if (nodes[i].active) {
        ++st.activeNodes;
      } else {
        ++st.inactiveNodes;
      }
      if (nodes[i].balanceFactor < -1 || nodes[i].balanceFactor > 1) {
        st.isBalanced = false;
      }
      if (nodes[i].parentId == -1) {
        st.treeHeight = nodes[i].height;
      }
    }
    return st;
  }

  static void computeTraversalsFromSnapshot(
      const vector<SnapshotNode> &nodes, vector<TraversalItem> &preorderOut,
      vector<TraversalItem> &inorderOut, vector<TraversalItem> &postorderOut) {
    preorderOut.clear();
    inorderOut.clear();
    postorderOut.clear();
    int rootIdx = findSnapshotRootIdx(nodes);
    if (rootIdx >= 0) {
      collectSnapshotPreorder(nodes, rootIdx, preorderOut);
      collectSnapshotInorder(nodes, rootIdx, inorderOut);
      collectSnapshotPostorder(nodes, rootIdx, postorderOut);
    }
  }

  static void computeCenteredViewportOrigin(int vpTop, int vpWidth,
                                            int vpHeight, int canvasWidth,
                                            int canvasHeight, int &outBaseX,
                                            int &outBaseY) {
    outBaseX = 1;
    if (canvasWidth < vpWidth) {
      outBaseX = 1 + (vpWidth - canvasWidth) / 2;
    }
    outBaseY = vpTop;
    if (canvasHeight < vpHeight) {
      outBaseY = vpTop + (vpHeight - canvasHeight) / 2;
    }
  }

  static void getConsoleSize(SHORT &cols, SHORT &rows) {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
      int w = static_cast<int>(csbi.srWindow.Right - csbi.srWindow.Left + 1);
      int h = static_cast<int>(csbi.srWindow.Bottom - csbi.srWindow.Top + 1);
      if (w >= 40 && h >= 18) {
        cols = static_cast<SHORT>(w);
        rows = static_cast<SHORT>(h);
      } else {
        cols = 120;
        rows = 35;
      }
    } else {
      cols = 120;
      rows = 35;
    }
  }

  static void renderFullFrame(const vector<SnapshotNode> &snapshot,
                              const string &currentFile, bool stepByStepMode,
                              bool useUnicode, const string &opTitle,
                              const string &opMessage,
                              RotationType::Value rotType, int stepNumber,
                              int totalSteps, int &offsetX, int &offsetY) {
    SHORT cols = 120;
    SHORT rows = 35;
    getConsoleSize(cols, rows);
    int w = static_cast<int>(cols);
    int h = static_cast<int>(rows);

    WORD palHeader = static_cast<WORD>(ConsolePalette::HEADER);
    WORD palMenu = static_cast<WORD>(ConsolePalette::MENU);
    WORD palNormal = static_cast<WORD>(ConsolePalette::NORMAL);
    WORD palAccent = static_cast<WORD>(ConsolePalette::ACCENT);
    WORD palConn = static_cast<WORD>(ConsolePalette::CONNECTOR);
    WORD palInactive = static_cast<WORD>(ConsolePalette::INACTIVE);
    WORD palWarning = static_cast<WORD>(ConsolePalette::WARNING);

    // Fila 0: Encabezado compacto
    clearLineAt(0, cols, palHeader);
    string modeStr = "DIRECTO";
    if (stepByStepMode) {
      modeStr = "PASO A PASO";
    }
    string charStr = "ASCII";
    if (useUnicode) {
      charStr = "UNICODE";
    }
    string fileLabel = currentFile;
    if (fileLabel.empty()) {
      fileLabel = "(sin archivo)";
    } else {
      size_t slashPos = fileLabel.find_last_of("\\/");
      if (slashPos != string::npos) {
        fileLabel = fileLabel.substr(slashPos + 1);
      }
    }
    string headerText = " PAA - ARBOLES AVL | Archivo: " + fileLabel +
                        " | Modo: " + modeStr + " | Graficos: " + charStr;
    gotoxy(0, 0);
    setColor(palHeader);
    cout << fitText(headerText, w);

    // Filas 1-2: Menu superior compacto
    clearLineAt(1, cols, palMenu);
    gotoxy(0, 1);
    setColor(palMenu);
    cout << fitText(" [1]Insertar [2]Eliminar [3]Buscar [4]Modificar "
                    "[5]Desact/React [6]Consultar",
                    w);

    clearLineAt(2, cols, palMenu);
    gotoxy(0, 2);
    setColor(palMenu);
    cout << fitText(" [7]Archivo [8]Modo Pasos [9]Unicode/ASCII [C]Limpiar "
                    "[V]Vars E/S [WASD/R]Camara [0]Salir",
                    w);

    // Filas 3-5: Panel de operacion actual y explicacion educativa
    clearLineAt(3, cols, palNormal);
    clearLineAt(4, cols, palNormal);
    clearLineAt(5, cols, palNormal);

    string stepInfo = "";
    if (totalSteps > 0) {
      stepInfo = " [Paso " + intToString98(stepNumber) + "/" +
                 intToString98(totalSteps) + "]";
    }
    gotoxy(1, 3);
    setColor(palAccent);
    cout << fitText("Operacion: " + opTitle + stepInfo +
                        " | Rotacion: " + rotationTypeToString(rotType),
                    w - 2);

    gotoxy(1, 4);
    setColor(palNormal);
    cout << fitText("Detalle: " + opMessage, w - 2);

    gotoxy(0, 5);
    setColor(palConn);
    string sepLine(static_cast<size_t>(w), '-');
    cout << sepLine;

    // Viewport central del arbol: filas 6 .. h - 7
    int vpTop = 6;
    int vpBottom = h - 7;
    int vpHeight = vpBottom - vpTop + 1;
    int vpWidth = w - 2;

    if (vpHeight < 3) {
      vpHeight = 3;
    }
    for (int r = vpTop; r <= vpBottom; ++r) {
      clearLineAt(static_cast<SHORT>(r), cols, palNormal);
    }

    if (snapshot.empty()) {
      gotoxy(2, static_cast<SHORT>(vpTop + vpHeight / 2));
      setColor(palInactive);
      cout << "(Arbol AVL vacio - presione [1] para insertar o [7] para cargar "
              "archivo)";
    } else {
      ConsoleTreeCanvas canvas = ConsoleLayoutEngine::computeConsoleTreeLayout(
          snapshot, vpWidth, useUnicode);

      // Posicion base centrada en X e Y segun el tamano actual del viewport,
      // con desplazamiento libre (offsetX, offsetY)
      int baseStartX = 1;
      int baseStartY = vpTop;
      computeCenteredViewportOrigin(vpTop, vpWidth, vpHeight, canvas.width,
                                    canvas.height, baseStartX, baseStartY);

      for (int r = 0; r < canvas.height; ++r) {
        int screenY = baseStartY + r - offsetY;
        if (screenY >= vpTop && screenY <= vpBottom) {
          int colStart = std::max(0, offsetX - (baseStartX - 1));
          int colEnd =
              std::min(canvas.width - 1, offsetX + (w - 2 - baseStartX));
          if (colStart <= colEnd) {
            int firstScreenX = baseStartX + colStart - offsetX;
            gotoxy(static_cast<SHORT>(firstScreenX),
                   static_cast<SHORT>(screenY));
            WORD activeColor = palNormal;
            setColor(activeColor);
            for (int c = colStart; c <= colEnd; ++c) {
              const ConsoleCell &cell =
                  canvas.grid[static_cast<size_t>(r)][static_cast<size_t>(c)];
              if (cell.color != activeColor) {
                activeColor = cell.color;
                setColor(activeColor);
              }
              cout << cell.glyph;
            }
          }
        }
      }

      // Indicadores visuales de desbordamiento respecto al viewport
      setColor(palWarning);
      if (baseStartX - offsetX < 1) {
        gotoxy(0, static_cast<SHORT>(vpTop + vpHeight / 2));
        cout << "<";
      }
      if (baseStartX + canvas.width - 1 - offsetX > w - 2) {
        gotoxy(static_cast<SHORT>(w - 1),
               static_cast<SHORT>(vpTop + vpHeight / 2));
        cout << ">";
      }
      if (baseStartY - offsetY < vpTop) {
        gotoxy(static_cast<SHORT>(w - 2), static_cast<SHORT>(vpTop));
        cout << "^";
      }
      if (baseStartY + canvas.height - 1 - offsetY > vpBottom) {
        gotoxy(static_cast<SHORT>(w - 2), static_cast<SHORT>(vpBottom));
        cout << "v";
      }
    }

    // Franja inferior fija (ultimas 6 filas): estadisticas + recorridos siempre
    // visibles
    int footerStart = h - 6;
    if (footerStart < vpBottom + 1) {
      footerStart = vpBottom + 1;
    }

    clearLineAt(static_cast<SHORT>(footerStart), cols, palConn);
    gotoxy(0, static_cast<SHORT>(footerStart));
    cout << sepLine;

    TreeStats st = computeStatsFromSnapshot(snapshot);
    vector<TraversalItem> preItems;
    vector<TraversalItem> inItems;
    vector<TraversalItem> postItems;
    computeTraversalsFromSnapshot(snapshot, preItems, inItems, postItems);

    string eqText = "EQUILIBRADO";
    if (!st.isBalanced) {
      eqText = "DESEQUILIBRADO";
    }
    string statsLine = " Nodos: " + intToString98(st.totalNodes) +
                       " | Activos: " + intToString98(st.activeNodes) +
                       " | Inactivos: " + intToString98(st.inactiveNodes) +
                       " | Altura: " + intToString98(st.treeHeight) +
                       " | AVL: " + eqText + " | Camara: (" +
                       intToString98(offsetX) + "," + intToString98(offsetY) +
                       ")";
    clearLineAt(static_cast<SHORT>(footerStart + 1), cols, palMenu);
    gotoxy(0, static_cast<SHORT>(footerStart + 1));
    setColor(palMenu);
    cout << fitText(statsLine, w);

    clearLineAt(static_cast<SHORT>(footerStart + 2), cols, palNormal);
    gotoxy(1, static_cast<SHORT>(footerStart + 2));
    setColor(palNormal);
    cout << formatTraversalLine("Preorden : ", preItems, w - 2);

    clearLineAt(static_cast<SHORT>(footerStart + 3), cols, palNormal);
    gotoxy(1, static_cast<SHORT>(footerStart + 3));
    setColor(palNormal);
    cout << formatTraversalLine("Inorden  : ", inItems, w - 2);

    clearLineAt(static_cast<SHORT>(footerStart + 4), cols, palNormal);
    gotoxy(1, static_cast<SHORT>(footerStart + 4));
    setColor(palNormal);
    cout << formatTraversalLine("Postorden: ", postItems, w - 2);

    clearLineAt(static_cast<SHORT>(footerStart + 5), cols, palAccent);
    gotoxy(1, static_cast<SHORT>(footerStart + 5));
    setColor(palAccent);
    if (totalSteps > 0) {
      cout << fitText("Paso a paso: [Esc] Pausar/Manual | [Enter] Sig. | "
                      "[Espacio] Reanudar | [F] Final",
                      w - 2);
    } else {
      cout << fitText("Seleccione una opcion del menu superior...", w - 2);
    }
    setColor(palNormal);
  }
};

class ConsoleApp {
private:
  AVLTree tree;
  string currentFile;
  bool stepByStepMode;
  bool useUnicode;
  int offsetX;
  int offsetY;
  string lastOpTitle;
  string lastMessage;
  RotationType::Value lastRotation;

  string promptLineOnFooter(const string &promptText) {
    SHORT cols = 120;
    SHORT rows = 35;
    ConsoleRenderer::getConsoleSize(cols, rows);
    SHORT promptRow = static_cast<SHORT>(rows - 1);

    gotoxy(0, promptRow);
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
                            static_cast<WORD>(ConsolePalette::ACCENT));
    string blanks(static_cast<size_t>(cols), ' ');
    cout << blanks;

    gotoxy(1, promptRow);
    cout << promptText;
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
                            static_cast<WORD>(ConsolePalette::NORMAL));

    string input;
    getline(cin, input);
    return trimWhitespace(input);
  }

  bool showStartupScreen() {
    bool decided = false;
    bool shouldRun = true;
    string feedback = "";

    while (!decided) {
      system("cls");
      system("color F0");
      SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
                              static_cast<WORD>(ConsolePalette::HEADER));
      gotoxy(4, 2);
      cout << "================================================================"
              "========";
      gotoxy(4, 3);
      cout << "         PROGRAMA DE APRENDIZAJE DE ARBOLES AVL (PAA) - "
              "CONSOLA         ";
      gotoxy(4, 4);
      cout << "================================================================"
              "========";

      SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
                              static_cast<WORD>(ConsolePalette::NORMAL));
      gotoxy(6, 7);
      cout << "Seleccione como desea iniciar el programa:";
      gotoxy(8, 9);
      cout << "[1] Iniciar con un arbol AVL vacio";
      gotoxy(8, 10);
      cout << "[2] Cargar un arbol AVL existente desde archivo (.txt)";
      gotoxy(8, 11);
      cout << "[3] Salir del programa";

      if (!feedback.empty()) {
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
                                static_cast<WORD>(ConsolePalette::WARNING));
        gotoxy(6, 13);
        cout << "Aviso: " << feedback;
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
                                static_cast<WORD>(ConsolePalette::NORMAL));
      }

      gotoxy(6, 15);
      cout << "Opcion [1/2/3]: ";
      int key = getch();

      if (key == '1') {
        tree.clear();
        currentFile = "";
        lastOpTitle = "INICIO";
        lastMessage = "Arbol AVL vacio inicializado correctamente.";
        lastRotation = RotationType::NONE;
        decided = true;
      } else if (key == '2') {
        string path;
        if (!openTxtFileDialog(false, "", path)) {
          feedback = "Seleccion de archivo cancelada.";
        } else {
          string err;
          if (PersistenceManager::loadFromFile(tree, path, err)) {
            currentFile = path;
            lastOpTitle = "CARGA INICIAL";
            lastMessage =
                "Arbol AVL cargado exitosamente desde '" + path + "'.";
            lastRotation = RotationType::NONE;
            decided = true;
          } else {
            feedback = err;
          }
        }
      } else if (key == '3') {
        shouldRun = false;
        decided = true;
      } else {
        feedback = "Opcion invalida. Presione 1, 2 o 3.";
      }
    }
    return shouldRun;
  }

  void playOperationReport(const OperationReport &report) {
    lastOpTitle = report.operationName;
    lastMessage = report.message;
    lastRotation = report.finalRotation;

    if (stepByStepMode && report.steps.size() > 1) {
      size_t idx = 0;
      bool finished = false;
      bool manualPaused = false;
      int total = static_cast<int>(report.steps.size());

      while (idx < report.steps.size() && !finished) {
        const OperationStep &st = report.steps[idx];
        ConsoleRenderer::renderFullFrame(
            st.nodes, currentFile, stepByStepMode, useUnicode,
            report.operationName + " - " + st.actionTitle, st.explanation,
            st.rotationType, st.stepIndex, total, offsetX, offsetY);

        if (!manualPaused) {
          // Modo automatico (1.0s): Esc pausa a modo manual, F va al final
          int elapsedMs = 0;
          while (elapsedMs < 1000 && !finished && !manualPaused) {
            Sleep(50);
            elapsedMs = elapsedMs + 50;
            if (kbhit()) {
              int k = getch();
              if (k == 0 || k == 224) {
                getch();
              } else if (k == 27) {
                manualPaused = true;
              } else if (k == 'f' || k == 'F') {
                finished = true;
              }
            }
          }
          if (!finished && !manualPaused) {
            ++idx;
          }
        } else {
          // Modo manual pausado: Enter avanza, Espacio reanuda automatico, F va
          // al final, WASD/flechas camara
          int key = getch();
          if (key == 0 || key == 224) {
            int ext = getch();
            if (ext == 75) {
              offsetX = offsetX + 6;
            } else if (ext == 77) {
              offsetX = offsetX - 6;
            } else if (ext == 72) {
              offsetY = offsetY + 2;
            } else if (ext == 80) {
              offsetY = offsetY - 2;
            }
          } else if (key == 'f' || key == 'F') {
            finished = true;
          } else if (key == 27) {
            if (idx > 0) {
              --idx;
            }
          } else if (key == 13) {
            ++idx;
          } else if (key == 32) {
            manualPaused = false;
            ++idx;
          } else if (key == 'a' || key == 'A') {
            offsetX = offsetX + 6;
          } else if (key == 'd' || key == 'D') {
            offsetX = offsetX - 6;
          } else if (key == 'w' || key == 'W') {
            offsetY = offsetY + 2;
          } else if (key == 's' || key == 'S') {
            offsetY = offsetY - 2;
          }
        }
      }
    }
  }

  void showModelVariablesModal() {
    system("cls");
    system("color F0");
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
                            static_cast<WORD>(ConsolePalette::HEADER));
    gotoxy(3, 1);
    cout << " VARIABLES DE ENTRADA Y SALIDA DEL MODELO AVL (TALLER 3 - PAA) ";

    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
                            static_cast<WORD>(ConsolePalette::ACCENT));
    gotoxy(3, 3);
    cout << "DATOS DE ENTRADA:";
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
                            static_cast<WORD>(ConsolePalette::NORMAL));
    gotoxy(5, 4);
    cout << "- Valor: numero (entero o decimal) para insertar, buscar, "
            "eliminar o consultar.";
    gotoxy(5, 5);
    cout << "- Nuevo valor: numero que reemplazara al nodo al modificarlo.";
    gotoxy(5, 6);
    cout << "- Operacion: Insertar, Eliminar, Buscar, Modificar, "
            "Desactivar/Reactivar (Nodo o Subarbol), Limpiar.";
    gotoxy(5, 7);
    cout << "- Inicio y archivo (.txt): elegir arbol vacio o cargar desde "
            "archivo.";

    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
                            static_cast<WORD>(ConsolePalette::ACCENT));
    gotoxy(3, 9);
    cout << "RESULTADOS MOSTRADOS (SALIDAS):";
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
                            static_cast<WORD>(ConsolePalette::NORMAL));
    TreeStats st = tree.getStats();
    gotoxy(5, 10);
    cout << "- Estado del arbol: Nodos totales=" << st.totalNodes
         << ", Activos=" << st.activeNodes << ", Inactivos=" << st.inactiveNodes
         << ", Altura=" << st.treeHeight
         << ", Siguiente nro.=" << tree.getNextNodeId();
    gotoxy(5, 11);
    cout << "- Ultima operacion: " << lastOpTitle
         << " | Giro aplicado: " << rotationTypeToString(lastRotation);
    gotoxy(5, 12);
    cout << "- Ultimo resultado: " << lastMessage;
    gotoxy(5, 13);
    cout << "- Recorridos visibles en pantalla (Preorden, Inorden y Postorden) "
            "y archivo guardado (.txt).";

    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
                            static_cast<WORD>(ConsolePalette::ACCENT));
    gotoxy(3, 16);
    cout << "Presione cualquier tecla para volver al arbol...";
    getch();
  }

  void handleDeactivateReactivateMenu() {
    string opt = promptLineOnFooter("Modo [1]Desact.Nodo [2]Desact.Subarbol "
                                    "[3]React.Nodo [4]React.Subarbol: ");
    if (opt != "1" && opt != "2" && opt != "3" && opt != "4") {
      lastOpTitle = "DESACTIVAR/REACTIVAR";
      lastMessage = "Operacion cancelada o modalidad invalida.";
      lastRotation = RotationType::NONE;
    } else {
      string valStr =
          promptLineOnFooter("Ingrese el valor del nodo objetivo: ");
      double val = 0.0;
      if (!parseNumericInput(valStr, val)) {
        lastOpTitle = "DESACTIVAR/REACTIVAR";
        lastMessage = "Entrada invalida: ingrese un numero valido.";
        lastRotation = RotationType::NONE;
      } else {
        OperationReport rep;
        if (opt == "1") {
          rep = tree.deactivateNode(val);
        } else if (opt == "2") {
          rep = tree.deactivateSubtree(val);
        } else if (opt == "3") {
          rep = tree.reactivateNode(val);
        } else {
          rep = tree.reactivateSubtree(val);
        }
        playOperationReport(rep);
      }
    }
  }

  void handleQueryNode() {
    string valStr = promptLineOnFooter("Valor del nodo a consultar: ");
    double val = 0.0;
    if (!parseNumericInput(valStr, val)) {
      lastOpTitle = "CONSULTAR";
      lastMessage = "Entrada invalida: ingrese un numero valido.";
      lastRotation = RotationType::NONE;
    } else {
      NodeQueryResult q = tree.queryNode(val);
      lastOpTitle = "CONSULTAR";
      lastRotation = RotationType::NONE;
      if (!q.found) {
        lastMessage = q.message;
      } else {
        string stStr = "Inactivo";
        if (q.active) {
          stStr = "Activo";
        }
        string blkStr = "No";
        if (q.operationallyBlocked) {
          blkStr = "Si";
        }
        string pStr = "NULL";
        if (q.hasParent) {
          pStr = formatForDisplay(q.parentValue);
        }
        string lStr = "NULL";
        if (q.hasLeft) {
          lStr = formatForDisplay(q.leftValue);
        }
        string rStr = "NULL";
        if (q.hasRight) {
          rStr = formatForDisplay(q.rightValue);
        }
        lastMessage = "ID=" + intToString98(q.id) +
                      " | Val=" + formatForStorage(q.value) +
                      " | Estado=" + stStr + " | Bloq=" + blkStr +
                      " | h=" + intToString98(q.height) +
                      " | FE=" + intToString98(q.balanceFactor) +
                      " | Prof=" + intToString98(q.depth) + " | P=" + pStr +
                      " I=" + lStr + " D=" + rStr;
      }
    }
  }

  void handleFileMenu() {
    string opt =
        promptLineOnFooter("Archivo: [1] Guardar (.txt) | [2] Cargar (.txt): ");
    if (opt == "1") {
      string defaultName = "datos_avl.txt";
      if (!currentFile.empty()) {
        size_t pos = currentFile.find_last_of("\\/");
        if (pos != string::npos) {
          defaultName = currentFile.substr(pos + 1);
        } else {
          defaultName = currentFile;
        }
      }
      string path;
      lastOpTitle = "GUARDAR ARCHIVO";
      lastRotation = RotationType::NONE;
      if (!openTxtFileDialog(true, defaultName, path)) {
        lastMessage = "Guardado cancelado por el usuario.";
      } else {
        string err;
        if (PersistenceManager::saveToFile(tree, path, err)) {
          currentFile = path;
          lastMessage = "Arbol guardado estructuralmente en '" + path + "'.";
        } else {
          lastMessage = "Error al guardar: " + err;
        }
      }
    } else if (opt == "2") {
      string path;
      lastOpTitle = "CARGAR ARCHIVO";
      lastRotation = RotationType::NONE;
      if (!openTxtFileDialog(false, "", path)) {
        lastMessage = "Carga cancelada por el usuario.";
      } else {
        string err;
        if (PersistenceManager::loadFromFile(tree, path, err)) {
          currentFile = path;
          offsetX = 0;
          offsetY = 0;
          lastMessage = "Arbol cargado y validado desde '" + path + "'.";
        } else {
          lastMessage = "Carga rechazada: " + err;
        }
      }
    } else {
      lastOpTitle = "ARCHIVO";
      lastMessage = "Operacion de archivo cancelada.";
      lastRotation = RotationType::NONE;
    }
  }

public:
  ConsoleApp()
      : tree(), currentFile(""), stepByStepMode(true), useUnicode(true),
        offsetX(0), offsetY(0), lastOpTitle("INICIO"), lastMessage("Listo."),
        lastRotation(RotationType::NONE) {}

  void run() {
    bool running = showStartupScreen();
    if (running) {
      system("cls");
      system("color F0");
    }

    while (running) {
      vector<SnapshotNode> currentSnap = tree.captureSnapshot();
      ConsoleRenderer::renderFullFrame(currentSnap, currentFile, stepByStepMode,
                                       useUnicode, lastOpTitle, lastMessage,
                                       lastRotation, 0, 0, offsetX, offsetY);

      int key = getch();
      if (key == 0 || key == 224) {
        int ext = getch();
        if (ext == 75) {
          offsetX = offsetX + 6;
        } else if (ext == 77) {
          offsetX = offsetX - 6;
        } else if (ext == 72) {
          offsetY = offsetY + 2;
        } else if (ext == 80) {
          offsetY = offsetY - 2;
        }
      } else if (key == '0') {
        string conf = promptLineOnFooter(
            "Esta seguro que desea salir del programa (S/N): ");
        if (conf == "s" || conf == "S") {
          running = false;
        } else {
          lastOpTitle = "SALIR";
          lastMessage = "Salida cancelada.";
          lastRotation = RotationType::NONE;
        }
      } else if (key == '1') {
        string raw = promptLineOnFooter("Insertar numero (entero o decimal): ");
        double val = 0.0;
        if (!parseNumericInput(raw, val)) {
          lastOpTitle = "INSERTAR";
          lastMessage = "Entrada invalida: ingrese un numero valido.";
          lastRotation = RotationType::NONE;
        } else {
          OperationReport rep = tree.insert(val);
          playOperationReport(rep);
        }
      } else if (key == '2') {
        string raw = promptLineOnFooter("Eliminar valor: ");
        double val = 0.0;
        if (!parseNumericInput(raw, val)) {
          lastOpTitle = "ELIMINAR";
          lastMessage = "Entrada invalida: ingrese un numero valido.";
          lastRotation = RotationType::NONE;
        } else {
          OperationReport rep = tree.remove(val);
          playOperationReport(rep);
        }
      } else if (key == '3') {
        string raw = promptLineOnFooter("Buscar valor: ");
        double val = 0.0;
        if (!parseNumericInput(raw, val)) {
          lastOpTitle = "BUSCAR";
          lastMessage = "Entrada invalida: ingrese un numero valido.";
          lastRotation = RotationType::NONE;
        } else {
          OperationReport rep = tree.search(val);
          playOperationReport(rep);
        }
      } else if (key == '4') {
        string rawOld = promptLineOnFooter("Modificar - Valor actual: ");
        double oldVal = 0.0;
        if (!parseNumericInput(rawOld, oldVal)) {
          lastOpTitle = "MODIFICAR";
          lastMessage = "Valor actual invalido o no finito.";
          lastRotation = RotationType::NONE;
        } else {
          string rawNew = promptLineOnFooter("Modificar - Nuevo valor: ");
          double newVal = 0.0;
          if (!parseNumericInput(rawNew, newVal)) {
            lastOpTitle = "MODIFICAR";
            lastMessage = "Nuevo valor invalido o no finita.";
            lastRotation = RotationType::NONE;
          } else {
            OperationReport rep = tree.modify(oldVal, newVal);
            playOperationReport(rep);
          }
        }
      } else if (key == '5') {
        handleDeactivateReactivateMenu();
      } else if (key == '6') {
        handleQueryNode();
      } else if (key == '7') {
        handleFileMenu();
      } else if (key == '8') {
        stepByStepMode = !stepByStepMode;
        lastOpTitle = "MODO PASOS";
        lastRotation = RotationType::NONE;
        if (stepByStepMode) {
          lastMessage = "Modo PASO A PASO activado.";
        } else {
          lastMessage = "Modo DIRECTO activado.";
        }
      } else if (key == '9') {
        useUnicode = !useUnicode;
        lastOpTitle = "GRAFICOS";
        lastRotation = RotationType::NONE;
        if (useUnicode) {
          lastMessage = "Conectores UNICODE activados.";
        } else {
          lastMessage = "Conectores ASCII activados.";
        }
      } else if (key == 'c' || key == 'C') {
        string conf =
            promptLineOnFooter("Confirmar limpieza del arbol (S/N): ");
        if (conf == "s" || conf == "S") {
          tree.clear();
          offsetX = 0;
          offsetY = 0;
          lastOpTitle = "LIMPIAR";
          lastMessage = "Arbol AVL limpiado completamente.";
          lastRotation = RotationType::NONE;
        } else {
          lastOpTitle = "LIMPIAR";
          lastMessage = "Limpieza cancelada.";
          lastRotation = RotationType::NONE;
        }
      } else if (key == 'v' || key == 'V') {
        showModelVariablesModal();
        system("cls");
        system("color F0");
      } else if (key == 'a' || key == 'A') {
        offsetX = offsetX + 6;
      } else if (key == 'd' || key == 'D') {
        offsetX = offsetX - 6;
      } else if (key == 'w' || key == 'W') {
        offsetY = offsetY + 2;
      } else if (key == 's' || key == 'S') {
        offsetY = offsetY - 2;
      } else if (key == 'r' || key == 'R') {
        offsetX = 0;
        offsetY = 0;
        lastOpTitle = "CAMARA";
        lastMessage = "Vista recentrada en (0, 0).";
        lastRotation = RotationType::NONE;
      }
    }

    system("cls");
    system("color F0");
    gotoxy(43, 12);
    cout << "Saliendo del programa...";
    Sleep(1000);
  }
};

// ============================================================================
// CAPA 5: AUTOPRUEBAS DE ETAPAS Y PUNTO DE ENTRADA
// ============================================================================

int runStage1SelfTests() {
  int failed = 0;
  double val = 0.0;

  // 1. Entero simple
  if (!parseNumericInput("42", val) || val != 42.0 ||
      formatForDisplay(val) != "42" || formatForStorage(val) != "42") {
    cout << "[FALLO] Caso '42'\n";
    ++failed;
  }

  // 2. Decimal negativo con ceros sobrantes
  if (!parseNumericInput("  -3.500  ", val) || val != -3.5 ||
      formatForDisplay(val) != "-3.5") {
    cout << "[FALLO] Caso '-3.500'\n";
    ++failed;
  }

  // 3. Decimal de alta precision (> 4 decimales, sin redondeo silencioso)
  if (!parseNumericInput("0.123456789012345", val)) {
    cout << "[FALLO] Parseo '0.123456789012345'\n";
    ++failed;
  } else {
    double roundTrip = 0.0;
    string stored = formatForStorage(val);
    if (!parseNumericInput(stored, roundTrip) || roundTrip != val) {
      cout << "[FALLO] Round-trip de precision completa\n";
      ++failed;
    }
    string truncated = formatForDisplay(val, 8);
    if (truncated.size() != 8 || truncated.substr(5, 3) != "...") {
      cout << "[FALLO] Abreviacion visual maxWidth=8: " << truncated << "\n";
      ++failed;
    }
  }

  // 4. Normalizacion de -0 a 0
  if (!parseNumericInput("-0", val) || val != 0.0 ||
      formatForStorage(val) != "0" || formatForDisplay(val) != "0") {
    cout << "[FALLO] Normalizacion '-0'\n";
    ++failed;
  }

  // 5. Rechazo de entradas no finitas o invalidas
  const char *invalidInputs[] = {"NaN",   "nan", "inf", "-inf",
                                 "12abc", "",    "   "};
  const size_t invalidCount = sizeof(invalidInputs) / sizeof(invalidInputs[0]);
  for (size_t i = 0; i < invalidCount; ++i) {
    if (parseNumericInput(invalidInputs[i], val)) {
      cout << "[FALLO] Debio rechazar: '" << invalidInputs[i] << "'\n";
      ++failed;
    }
  }

  // 6. Verificacion de NOMINMAX con std::min y std::max
  int minVal = std::min(10, 20);
  int maxVal = std::max(10, 20);
  if (minVal != 10 || maxVal != 20) {
    cout << "[FALLO] NOMINMAX / std::min / std::max\n";
    ++failed;
  }

  // 7. Verificacion de estructuras de contrato de trazas
  OperationReport report;
  report.success = true;
  report.operationName = "TEST_ETAPA_1";
  report.finalRotation = RotationType::LL;
  OperationStep step;
  step.stepIndex = 1;
  step.actionTitle = "Inicio";
  step.nodes.push_back(SnapshotNode(1, 50.0, 1, 0, true, -1, -1, -1,
                                    NodeStateHighlight::INSERTED));
  report.steps.push_back(step);
  if (report.steps.size() != 1 || report.steps[0].nodes.size() != 1 ||
      report.steps[0].nodes[0].id != 1) {
    cout << "[FALLO] Estructuras de traza\n";
    ++failed;
  }

  if (failed == 0) {
    cout << "[OK] Todas las pruebas de la Etapa 1 (C++98) pasaron "
            "correctamente.\n";
  }
  return failed;
}

bool checkTraversalEquals(const vector<TraversalItem> &items,
                          const double *expected, size_t count) {
  if (items.size() != count) {
    return false;
  }
  for (size_t i = 0; i < count; ++i) {
    if (items[i].value != expected[i]) {
      return false;
    }
  }
  return true;
}

int runStage2SelfTests() {
  int failed = 0;
  AVLTree tree;

  // 1. Arbol vacio: estadisticas, recorridos y busqueda
  TreeStats emptyStats = tree.getStats();
  if (!tree.isEmpty() || emptyStats.totalNodes != 0 ||
      emptyStats.treeHeight != 0 || !emptyStats.isBalanced ||
      !tree.getPreorder().empty() || !tree.getInorder().empty() ||
      !tree.getPostorder().empty()) {
    cout << "[FALLO] Estado inicial de arbol vacio\n";
    ++failed;
  }
  OperationReport emptySearch = tree.search(10.0);
  if (emptySearch.success || emptySearch.steps.size() != 1) {
    cout << "[FALLO] Busqueda en arbol vacio\n";
    ++failed;
  }

  // 1b. Busqueda con valores no finitos (NaN e infinito)
  double posInf = DBL_MAX * 2.0;
  double negInf = -DBL_MAX * 2.0;
  double nanVal = posInf - posInf;
  OperationReport rPosInf = tree.search(posInf);
  OperationReport rNegInf = tree.search(negInf);
  OperationReport rNan = tree.search(nanVal);
  if (rPosInf.success || rNegInf.success || rNan.success ||
      rPosInf.message.find("no finito") == string::npos ||
      rNegInf.message.find("no finito") == string::npos ||
      rNan.message.find("no finito") == string::npos) {
    cout << "[FALLO] Busqueda debio rechazar NaN e infinitos con mensaje "
            "explicito\n";
    ++failed;
  }

  // 2. Arbol de un solo nodo
  if (!tree.insertPreliminaryBST(50.0)) {
    cout << "[FALLO] Insercion de raiz 50\n";
    ++failed;
  }
  TreeStats oneStats = tree.getStats();
  if (oneStats.totalNodes != 1 || oneStats.activeNodes != 1 ||
      oneStats.inactiveNodes != 0 || oneStats.treeHeight != 1 ||
      !oneStats.isBalanced) {
    cout << "[FALLO] Estadisticas con 1 nodo\n";
    ++failed;
  }
  OperationReport rootSearch = tree.search(50.0);
  if (!rootSearch.success || rootSearch.steps.size() != 1 ||
      rootSearch.steps[0].nodes.size() != 1 ||
      rootSearch.steps[0].nodes[0].highlight != NodeStateHighlight::TARGET) {
    cout << "[FALLO] Busqueda exitosa en raiz\n";
    ++failed;
  }

  // 3. Arbol balanceado de 7 nodos y verificacion de recorridos y busqueda
  const double values[] = {30.0, 70.0, 20.0, 40.0, 60.0, 80.0};
  for (size_t i = 0; i < 6; ++i) {
    if (!tree.insertPreliminaryBST(values[i])) {
      cout << "[FALLO] Insercion preliminar " << values[i] << "\n";
      ++failed;
    }
  }
  // Intento de duplicado en insercion preliminar
  if (tree.insertPreliminaryBST(40.0)) {
    cout << "[FALLO] Debio rechazar duplicado 40\n";
    ++failed;
  }

  TreeStats sevenStats = tree.getStats();
  if (sevenStats.totalNodes != 7 || sevenStats.treeHeight != 3 ||
      !sevenStats.isBalanced) {
    cout << "[FALLO] Estadisticas de 7 nodos\n";
    ++failed;
  }

  const double expectedPre[] = {50.0, 30.0, 20.0, 40.0, 70.0, 60.0, 80.0};
  const double expectedIn[] = {20.0, 30.0, 40.0, 50.0, 60.0, 70.0, 80.0};
  const double expectedPost[] = {20.0, 40.0, 30.0, 60.0, 80.0, 70.0, 50.0};
  if (!checkTraversalEquals(tree.getPreorder(), expectedPre, 7) ||
      !checkTraversalEquals(tree.getInorder(), expectedIn, 7) ||
      !checkTraversalEquals(tree.getPostorder(), expectedPost, 7)) {
    cout << "[FALLO] Recorridos Preorden/Inorden/Postorden\n";
    ++failed;
  }

  // Busqueda exitosa en hoja (40): ruta 50 -> 30 -> 40 (3 pasos)
  OperationReport hitLeaf = tree.search(40.0);
  if (!hitLeaf.success || hitLeaf.steps.size() != 3) {
    cout << "[FALLO] Busqueda exitosa en hoja 40\n";
    ++failed;
  }

  // Busqueda fallida (65): ruta 50 -> 70 -> 60 -> no encontrado (4 pasos)
  OperationReport missSearch = tree.search(65.0);
  if (missSearch.success || missSearch.steps.size() != 4) {
    cout << "[FALLO] Busqueda fallida 65\n";
    ++failed;
  }

  // 4. Limpieza completa y reinicio de nextNodeId
  tree.clear();
  TreeStats clearedStats = tree.getStats();
  if (!tree.isEmpty() || clearedStats.totalNodes != 0 ||
      clearedStats.treeHeight != 0 || tree.getNextNodeId() != 1) {
    cout << "[FALLO] Limpieza clear()\n";
    ++failed;
  }

  if (failed == 0) {
    cout << "[OK] Todas las pruebas de la Etapa 2 (C++98) pasaron "
            "correctamente.\n";
  }
  return failed;
}

int runStage3SelfTests() {
  int failed = 0;

  // 1. Rotacion LL: [30, 20, 10] -> Preorden [20, 10, 30]
  {
    AVLTree t;
    t.insert(30.0);
    t.insert(20.0);
    OperationReport rep = t.insert(10.0);
    const double expPre[] = {20.0, 10.0, 30.0};
    if (!rep.success || rep.finalRotation != RotationType::LL ||
        !t.verifyAVLInvariants() ||
        !checkTraversalEquals(t.getPreorder(), expPre, 3)) {
      cout << "[FALLO] Rotacion LL\n";
      ++failed;
    }
  }

  // 2. Rotacion RR: [10, 20, 30] -> Preorden [20, 10, 30]
  {
    AVLTree t;
    t.insert(10.0);
    t.insert(20.0);
    OperationReport rep = t.insert(30.0);
    const double expPre[] = {20.0, 10.0, 30.0};
    if (!rep.success || rep.finalRotation != RotationType::RR ||
        !t.verifyAVLInvariants() ||
        !checkTraversalEquals(t.getPreorder(), expPre, 3)) {
      cout << "[FALLO] Rotacion RR\n";
      ++failed;
    }
  }

  // 3. Rotacion LR: [30, 10, 20] -> Preorden [20, 10, 30]
  {
    AVLTree t;
    t.insert(30.0);
    t.insert(10.0);
    OperationReport rep = t.insert(20.0);
    const double expPre[] = {20.0, 10.0, 30.0};
    if (!rep.success || rep.finalRotation != RotationType::LR ||
        rep.steps.size() < 6 || !t.verifyAVLInvariants() ||
        !checkTraversalEquals(t.getPreorder(), expPre, 3)) {
      cout << "[FALLO] Rotacion LR\n";
      ++failed;
    }
  }

  // 4. Rotacion RL: [10, 30, 20] -> Preorden [20, 10, 30]
  {
    AVLTree t;
    t.insert(10.0);
    t.insert(30.0);
    OperationReport rep = t.insert(20.0);
    const double expPre[] = {20.0, 10.0, 30.0};
    if (!rep.success || rep.finalRotation != RotationType::RL ||
        rep.steps.size() < 6 || !t.verifyAVLInvariants() ||
        !checkTraversalEquals(t.getPreorder(), expPre, 3)) {
      cout << "[FALLO] Rotacion RL\n";
      ++failed;
    }
  }

  // 5. Insercion creciente 1..15
  {
    AVLTree t;
    bool allOk = true;
    for (int i = 1; i <= 15; ++i) {
      OperationReport rep = t.insert(static_cast<double>(i));
      if (!rep.success || !t.verifyAVLInvariants()) {
        allOk = false;
      }
    }
    TreeStats st = t.getStats();
    if (!allOk || st.totalNodes != 15 || st.treeHeight != 4 || !st.isBalanced) {
      cout << "[FALLO] Insercion creciente 1..15\n";
      ++failed;
    }
  }

  // 6. Negativos, decimales de alta precision y duplicados activos/inactivos
  {
    AVLTree t;
    const double nums[] = {-50.0, -100.0,      -20.0,      0.0,
                           -30.0, 0.123456789, 0.123456788};
    for (size_t i = 0; i < 7; ++i) {
      OperationReport rep = t.insert(nums[i]);
      if (!rep.success || !t.verifyAVLInvariants()) {
        cout << "[FALLO] Insercion negativo/decimal " << nums[i] << "\n";
        ++failed;
      }
    }
    // Duplicado activo (-0.0 == 0.0)
    OperationReport dupZero = t.insert(-0.0);
    if (dupZero.success) {
      cout << "[FALLO] Debio rechazar -0.0 duplicado de 0.0\n";
      ++failed;
    }
    // Duplicado inactivo
    t.setActiveFlagForTesting(-100.0, false);
    OperationReport dupInactive = t.insert(-100.0);
    if (dupInactive.success) {
      cout << "[FALLO] Debio rechazar duplicado inactivo -100\n";
      ++failed;
    }
    // Bloqueo por ancestro inactivo (-150 bajaria bajo -100 inactivo)
    OperationReport blockedIns = t.insert(-150.0);
    if (blockedIns.success) {
      cout << "[FALLO] Debio bloquear insercion bajo ancestro inactivo -100\n";
      ++failed;
    }
  }

  // 7. Conservacion de id y active durante rotacion con nodo inactivo
  {
    AVLTree t;
    t.insert(50.0); // ID 1
    t.insert(30.0); // ID 2
    t.insert(70.0); // ID 3
    t.insert(60.0); // ID 4
    t.insert(80.0); // ID 5
    t.setActiveFlagForTesting(30.0, false);

    // Insertar 90 en rama derecha activa provoca rotacion RR en raiz 50,
    // arrastrando a 30 (ID 2, inactivo) sin alterar su ID ni estado.
    OperationReport rep = t.insert(90.0);
    if (!rep.success || rep.finalRotation != RotationType::RR ||
        !t.verifyAVLInvariants()) {
      cout << "[FALLO] Rotacion con nodo inactivo en rama opuesta\n";
      ++failed;
    } else {
      vector<TraversalItem> inorder = t.getInorder();
      bool found30Ok = false;
      for (size_t i = 0; i < inorder.size(); ++i) {
        if (inorder[i].value == 30.0 && inorder[i].id == 2 &&
            !inorder[i].active) {
          found30Ok = true;
        }
      }
      if (!found30Ok) {
        cout << "[FALLO] Nodo 30 perdio su ID=2 o estado active=false tras "
                "rotar\n";
        ++failed;
      }
    }
  }

  if (failed == 0) {
    cout << "[OK] Todas las pruebas de la Etapa 3 (C++98) pasaron "
            "correctamente.\n";
  }
  return failed;
}

int runStage4SelfTests() {
  int failed = 0;

  // 1. Arbol vacio, inexistente y no finitos
  {
    AVLTree t;
    double posInf = DBL_MAX * 2.0;
    double nanVal = posInf - posInf;
    if (t.remove(10.0).success || t.remove(posInf).success ||
        t.remove(nanVal).success) {
      cout << "[FALLO] Eliminacion en arbol vacio / no finitos\n";
      ++failed;
    }
  }

  // 2. Eliminar unico nodo (raiz)
  {
    AVLTree t;
    t.insert(50.0);
    OperationReport rep = t.remove(50.0);
    if (!rep.success || !t.isEmpty() || !t.verifyAVLInvariants()) {
      cout << "[FALLO] Eliminacion de unico nodo raiz\n";
      ++failed;
    }
  }

  // 3. Eliminacion de hoja y de nodo con 1 hijo (izq y der)
  {
    AVLTree t;
    t.insert(20.0);
    t.insert(10.0);
    t.insert(30.0);
    t.insert(5.0);
    t.insert(40.0);

    // Eliminar hoja 5
    OperationReport r1 = t.remove(5.0);
    // Eliminar nodo con 1 hijo derecho (30 -> 40)
    OperationReport r2 = t.remove(30.0);
    t.insert(2.0);
    // Eliminar nodo con 1 hijo izquierdo (10 -> 2)
    OperationReport r3 = t.remove(10.0);

    const double expIn[] = {2.0, 20.0, 40.0};
    if (!r1.success || !r2.success || !r3.success || !t.verifyAVLInvariants() ||
        !checkTraversalEquals(t.getInorder(), expIn, 3)) {
      cout << "[FALLO] Eliminacion hoja y 1 hijo\n";
      ++failed;
    }
  }

  // 4. Eliminacion con 2 hijos (caso A: sucesor es hijo directo derecho)
  //    Verificar conservacion exacta de id, value y active del sucesor
  {
    AVLTree t;
    t.insert(20.0); // ID 1
    t.insert(10.0); // ID 2
    t.insert(30.0); // ID 3
    t.insert(40.0); // ID 4

    OperationReport rep = t.remove(20.0);
    vector<TraversalItem> pre = t.getPreorder();
    if (!rep.success || !t.verifyAVLInvariants() || pre.size() != 3 ||
        pre[0].value != 30.0 || pre[0].id != 3 || !pre[0].active) {
      cout << "[FALLO] Eliminacion 2 hijos (sucesor directo): id/valor raiz\n";
      ++failed;
    }
  }

  // 5. Eliminacion con 2 hijos (caso B: sucesor mas profundo en subarbol
  // derecho)
  //    Verificar conservacion exacta de id, value y active del sucesor
  {
    AVLTree t;
    t.insert(20.0); // ID 1
    t.insert(10.0); // ID 2
    t.insert(30.0); // ID 3
    t.insert(25.0); // ID 4 (sucesor inorden de 20)
    t.insert(40.0); // ID 5

    OperationReport rep = t.remove(20.0);
    vector<TraversalItem> pre = t.getPreorder();
    const double expIn[] = {10.0, 25.0, 30.0, 40.0};
    if (!rep.success || !t.verifyAVLInvariants() || pre.size() != 4 ||
        pre[0].value != 25.0 || pre[0].id != 4 || !pre[0].active ||
        !checkTraversalEquals(t.getInorder(), expIn, 4)) {
      cout << "[FALLO] Eliminacion 2 hijos (sucesor profundo): id=4 esperado\n";
      ++failed;
    }
  }

  // 6. Eliminacion repetida de la raiz hasta vaciar completamente
  {
    AVLTree t;
    const double vals[] = {50.0, 25.0, 75.0, 10.0, 30.0, 60.0, 90.0, 5.0, 35.0};
    for (size_t i = 0; i < 9; ++i) {
      t.insert(vals[i]);
    }
    bool allOk = true;
    while (!t.isEmpty() && allOk) {
      double currentRootVal = t.getPreorder()[0].value;
      OperationReport rep = t.remove(currentRootVal);
      if (!rep.success || !t.verifyAVLInvariants()) {
        allOk = false;
      }
    }
    if (!allOk || !t.isEmpty()) {
      cout << "[FALLO] Eliminacion iterativa de la raiz hasta vaciar\n";
      ++failed;
    }
  }

  // 7. Rebalanceo en cadena tras eliminar (arbol de altura 4 tipo Fibonacci)
  {
    AVLTree t;
    const double vals[] = {50.0, 30.0, 70.0, 20.0, 40.0, 60.0,
                           80.0, 10.0, 25.0, 35.0, 5.0};
    for (size_t i = 0; i < 11; ++i) {
      t.insert(vals[i]);
    }
    OperationReport r1 = t.remove(80.0);
    bool inv1 = t.verifyAVLInvariants();
    OperationReport r2 = t.remove(60.0);
    bool inv2 = t.verifyAVLInvariants();
    OperationReport r3 = t.remove(70.0);
    bool inv3 = t.verifyAVLInvariants();

    if (!r1.success || !r2.success || !r3.success || !inv1 || !inv2 || !inv3 ||
        t.getStats().totalNodes != 8) {
      cout << "[FALLO] Rebalanceo multiple en cadena tras eliminar\n";
      ++failed;
    }
  }

  // 8. Bloqueo por desactivacion: nodo inactivo, ancestro inactivo y sucesor
  // inactivo
  {
    AVLTree t;
    t.insert(20.0);
    t.insert(10.0);
    t.insert(30.0);
    t.insert(25.0);
    t.insert(40.0);

    // 8a. Sucesor inorden (25) inactivo bloquea eliminacion de 20
    t.setActiveFlagForTesting(25.0, false);
    if (t.remove(20.0).success || t.getStats().totalNodes != 5) {
      cout << "[FALLO] Debio bloquear eliminacion de 20 por sucesor 25 "
              "inactivo\n";
      ++failed;
    }

    // 8b. Nodo inactivo (25) no puede eliminarse
    if (t.remove(25.0).success) {
      cout
          << "[FALLO] Debio bloquear eliminacion directa de nodo inactivo 25\n";
      ++failed;
    }

    // 8c. Hijo activo (40) bajo ancestro inactivo (30) no puede eliminarse
    t.setActiveFlagForTesting(25.0, true);
    t.setActiveFlagForTesting(30.0, false);
    if (t.remove(40.0).success) {
      cout << "[FALLO] Debio bloquear eliminacion de 40 bajo ancestro inactivo "
              "30\n";
      ++failed;
    }
  }

  if (failed == 0) {
    cout << "[OK] Todas las pruebas de la Etapa 4 (C++98) pasaron "
            "correctamente.\n";
  }
  return failed;
}

int runStage5SelfTests() {
  int failed = 0;

  // 1. Consulta detallada (queryNode) con decimal largo y metadatos completos
  {
    AVLTree t;
    t.insert(50.0);
    t.insert(30.0);
    t.insert(70.0);
    t.insert(3.141592653589793);

    NodeQueryResult qPi = t.queryNode(3.141592653589793);
    if (!qPi.found || qPi.value != 3.141592653589793 || !qPi.active ||
        qPi.blockedByAncestor || qPi.operationallyBlocked || qPi.depth != 2 ||
        !qPi.hasParent || qPi.parentValue != 30.0 || qPi.hasLeft ||
        qPi.hasRight) {
      cout << "[FALLO] queryNode sobre decimal de alta precision\n";
      ++failed;
    }

    double posInf = DBL_MAX * 2.0;
    double nanVal = posInf - posInf;
    if (t.queryNode(999.0).found || t.queryNode(posInf).found ||
        t.queryNode(nanVal).found) {
      cout << "[FALLO] queryNode inexistente o no finito\n";
      ++failed;
    }
  }

  // 2. Modificacion (modify): hoja a raiz, rechazo duplicado activo e inactivo
  {
    AVLTree t;
    t.insert(50.0);
    t.insert(30.0);
    t.insert(70.0);
    t.insert(20.0);
    t.insert(40.0);

    // Modificar 20 -> 55 (reubica en otra rama manteniendo AVL)
    OperationReport rMod = t.modify(20.0, 55.0);
    if (!rMod.success || !t.verifyAVLInvariants() || t.queryNode(20.0).found ||
        !t.queryNode(55.0).found) {
      cout << "[FALLO] Modificacion valida 20 -> 55\n";
      ++failed;
    }

    // Rechazar modificacion hacia duplicado activo (70)
    if (t.modify(55.0, 70.0).success || !t.queryNode(55.0).found) {
      cout << "[FALLO] Debio rechazar modificacion hacia duplicado activo\n";
      ++failed;
    }

    // Desactivar 40 y rechazar modificacion hacia duplicado INACTIVO (40)
    t.deactivateNode(40.0);
    if (t.modify(55.0, 40.0).success || !t.queryNode(55.0).found) {
      cout << "[FALLO] Debio rechazar modificacion hacia duplicado inactivo\n";
      ++failed;
    }

    // Rechazar modificacion de un nodo inactivo (40)
    if (t.modify(40.0, 41.0).success) {
      cout << "[FALLO] Debio rechazar modificacion de nodo inactivo\n";
      ++failed;
    }
  }

  // 3. PA-17: Desactivacion individual vs cascada y reactivacion bajo ancestro
  // inactivo
  {
    AVLTree t;
    t.insert(50.0);
    t.insert(30.0);
    t.insert(70.0);
    t.insert(20.0);
    t.insert(40.0);

    // Desactivar solo 30 (individual): 20 y 40 conservan active=true pero
    // quedan bloqueados
    t.deactivateNode(30.0);
    NodeQueryResult q30 = t.queryNode(30.0);
    NodeQueryResult q20 = t.queryNode(20.0);
    if (q30.active || !q30.operationallyBlocked || !q20.active ||
        !q20.blockedByAncestor || !q20.operationallyBlocked) {
      cout << "[FALLO] deactivateNode individual y bloqueo de descendientes\n";
      ++failed;
    }

    // Desactivar tambien 20 individualmente y luego reactivar 20 bajo ancestro
    // inactivo 30
    t.deactivateNode(20.0);
    OperationReport rReact20 = t.reactivateNode(20.0);
    NodeQueryResult q20After = t.queryNode(20.0);
    if (!rReact20.success || !q20After.active || !q20After.blockedByAncestor ||
        !q20After.operationallyBlocked) {
      cout << "[FALLO] reactivateNode bajo ancestro inactivo\n";
      ++failed;
    }

    // Aunque 20 tiene active=true, su CRUD sigue bloqueado hasta reactivar a 30
    if (t.remove(20.0).success || t.modify(20.0, 21.0).success) {
      cout << "[FALLO] CRUD en 20 debio seguir bloqueado por ancestro 30 "
              "inactivo\n";
      ++failed;
    }

    // Al reactivar 30, 20 recupera disponibilidad operativa completa
    t.reactivateNode(30.0);
    NodeQueryResult q20Free = t.queryNode(20.0);
    if (q20Free.operationallyBlocked || !t.modify(20.0, 21.0).success ||
        !t.verifyAVLInvariants()) {
      cout << "[FALLO] Disponibilidad operativa tras reactivar ancestro 30\n";
      ++failed;
    }
  }

  // 4. PA-17B: Reactivacion en cascada tras desactivacion individual previa
  {
    AVLTree t;
    t.insert(30.0);
    t.insert(20.0);
    t.insert(40.0);

    // Desactivar 20 individualmente -> desactivar subarbol 30 en cascada ->
    // reactivar subarbol 30
    t.deactivateNode(20.0);
    t.deactivateSubtree(30.0);
    OperationReport rSub = t.reactivateSubtree(30.0);

    NodeQueryResult q30 = t.queryNode(30.0);
    NodeQueryResult q20 = t.queryNode(20.0);
    NodeQueryResult q40 = t.queryNode(40.0);
    if (!rSub.success || !q30.active || !q20.active || !q40.active ||
        q30.operationallyBlocked || q20.operationallyBlocked ||
        q40.operationallyBlocked) {
      cout << "[FALLO] PA-17B: reactivateSubtree debio dejar 30, 20 y 40 en "
              "active=true\n";
      ++failed;
    }
  }

  // 5. Rotacion sobre subarbol mixto activo/inactivo conservando active e id
  // individuales
  {
    AVLTree t;
    t.insert(50.0);         // ID 1
    t.insert(30.0);         // ID 2
    t.insert(70.0);         // ID 3
    t.insert(60.0);         // ID 4
    t.insert(80.0);         // ID 5
    t.deactivateNode(30.0); // ID 2 inactivo; 50, 70, 60, 80 activos

    // Insertar 90 en rama derecha activa provoca rotacion RR en raiz 50
    OperationReport rIns = t.insert(90.0);
    NodeQueryResult q30 = t.queryNode(30.0);
    NodeQueryResult q50 = t.queryNode(50.0);
    if (!rIns.success || rIns.finalRotation != RotationType::RR ||
        !t.verifyAVLInvariants() || q30.id != 2 || q30.active || q50.id != 1 ||
        !q50.active) {
      cout << "[FALLO] Conservacion de estados mixtos e id durante rotacion\n";
      ++failed;
    }
  }

  if (failed == 0) {
    cout << "[OK] Todas las pruebas de la Etapa 5 (C++98) pasaron "
            "correctamente.\n";
  }
  return failed;
}

bool writeRawTextFile(const string &path, const string &content) {
  ofstream out(path.c_str());
  if (!out.is_open()) {
    return false;
  }
  out << content;
  out.close();
  return true;
}

int runStage6SelfTests() {
  int failed = 0;
  const string validPath = "test_stage6_valid.txt";
  const string emptyPath = "test_stage6_empty.txt";
  const string badPath = "test_stage6_bad.txt";
  string err;

  // 1. PA-18 completo: [10, 20, 30, 40, 50, 3.141592653589793], eliminar 20,
  //    deactivateNode(40), guardar -> limpiar -> recargar -> insertar 60
  {
    AVLTree t;
    t.insert(10.0);
    t.insert(20.0);
    t.insert(30.0);
    t.insert(40.0);
    t.insert(50.0);
    t.insert(3.141592653589793);
    t.remove(20.0);
    t.deactivateNode(40.0);

    vector<TraversalItem> preBefore = t.getPreorder();
    vector<TraversalItem> inBefore = t.getInorder();
    vector<TraversalItem> postBefore = t.getPostorder();
    int nextIdBefore = t.getNextNodeId();

    if (!PersistenceManager::saveToFile(t, validPath, err)) {
      cout << "[FALLO] Guardar PA-18: " << err << "\n";
      ++failed;
    }

    t.clear();
    if (!PersistenceManager::loadFromFile(t, validPath, err)) {
      cout << "[FALLO] Cargar PA-18: " << err << "\n";
      ++failed;
    }

    vector<TraversalItem> preAfter = t.getPreorder();
    vector<TraversalItem> inAfter = t.getInorder();
    vector<TraversalItem> postAfter = t.getPostorder();

    bool exactMatch = (t.getNextNodeId() == nextIdBefore) &&
                      (preBefore.size() == preAfter.size()) &&
                      (inBefore.size() == inAfter.size()) &&
                      (postBefore.size() == postAfter.size()) &&
                      t.verifyAVLInvariants();

    if (exactMatch) {
      for (size_t i = 0; i < preBefore.size(); ++i) {
        if (preBefore[i].id != preAfter[i].id ||
            preBefore[i].value != preAfter[i].value ||
            preBefore[i].active != preAfter[i].active ||
            inBefore[i].id != inAfter[i].id ||
            postBefore[i].id != postAfter[i].id) {
          exactMatch = false;
        }
      }
    }

    NodeQueryResult qPi = t.queryNode(3.141592653589793);
    NodeQueryResult q40 = t.queryNode(40.0);
    if (!exactMatch || !qPi.found || qPi.value != 3.141592653589793 ||
        !q40.found || q40.active) {
      cout << "[FALLO] PA-18: topologia, id, next_id, precision o active no "
              "coinciden\n";
      ++failed;
    }

    // 40 esta inactivo y es ancestro de 60: primero verificamos que 60 queda
    // bloqueado (el estado active=false se preserva operativamente), luego
    // reactivamos 40 e insertamos 60 comprobando id >= nextIdBefore sin
    // colision
    if (t.insert(60.0).success) {
      cout << "[FALLO] PA-18: insercion de 60 debio bloquearse bajo 40 "
              "inactivo\n";
      ++failed;
    }
    t.reactivateNode(40.0);
    OperationReport ins60 = t.insert(60.0);
    NodeQueryResult q60 = t.queryNode(60.0);
    if (!ins60.success || !q60.found || q60.id < nextIdBefore ||
        !t.verifyAVLInvariants()) {
      cout << "[FALLO] PA-18: insercion post-carga genero colision o fallo\n";
      ++failed;
    }
  }

  // 2. Guardar y recargar arbol vacio
  {
    AVLTree t;
    if (!PersistenceManager::saveToFile(t, emptyPath, err) ||
        !PersistenceManager::loadFromFile(t, emptyPath, err) || !t.isEmpty() ||
        t.getNextNodeId() != 1) {
      cout << "[FALLO] Persistencia de arbol vacio\n";
      ++failed;
    }
  }

  // 3. Pruebas negativas: archivos invalidos no deben danar el arbol actual
  {
    AVLTree t;
    t.insert(100.0);
    t.insert(50.0);
    t.insert(150.0);

    // 3a. Archivo inexistente
    if (PersistenceManager::loadFromFile(t, "archivo_no_existe_xyz.txt", err)) {
      cout << "[FALLO] Debio rechazar archivo inexistente\n";
      ++failed;
    }

    // 3b. Ciclo (0 -> 1 y 1 -> 0)
    writeRawTextFile(badPath, "PAA_AVL_STRUCT_V1\nCOUNT 2\nROOT 0\nNEXT_ID 3\n"
                              "0 1 10 1 -1 1\n1 2 20 1 0 -1\n");
    if (PersistenceManager::loadFromFile(t, badPath, err)) {
      cout << "[FALLO] Debio rechazar archivo con ciclo\n";
      ++failed;
    }

    // 3c. ID duplicado
    writeRawTextFile(badPath, "PAA_AVL_STRUCT_V1\nCOUNT 2\nROOT 0\nNEXT_ID 5\n"
                              "0 1 10 1 -1 1\n1 1 20 1 -1 -1\n");
    if (PersistenceManager::loadFromFile(t, badPath, err)) {
      cout << "[FALLO] Debio rechazar archivo con ID duplicado\n";
      ++failed;
    }

    // 3d. NEXT_ID <= max(id)
    writeRawTextFile(badPath, "PAA_AVL_STRUCT_V1\nCOUNT 2\nROOT 0\nNEXT_ID 2\n"
                              "0 1 10 1 -1 1\n1 2 20 1 -1 -1\n");
    if (PersistenceManager::loadFromFile(t, badPath, err)) {
      cout << "[FALLO] Debio rechazar archivo con NEXT_ID <= max(id)\n";
      ++failed;
    }

    // 3e. Valor numerico duplicado
    writeRawTextFile(badPath, "PAA_AVL_STRUCT_V1\nCOUNT 2\nROOT 0\nNEXT_ID 3\n"
                              "0 1 10 1 -1 1\n1 2 10 1 -1 -1\n");
    if (PersistenceManager::loadFromFile(t, badPath, err)) {
      cout << "[FALLO] Debio rechazar archivo con valor duplicado\n";
      ++failed;
    }

    // 3f. Violacion de orden BST (hijo izquierdo 50 > raiz 10)
    writeRawTextFile(badPath, "PAA_AVL_STRUCT_V1\nCOUNT 2\nROOT 0\nNEXT_ID 3\n"
                              "0 1 10 1 1 -1\n1 2 50 1 -1 -1\n");
    if (PersistenceManager::loadFromFile(t, badPath, err)) {
      cout << "[FALLO] Debio rechazar archivo con violacion BST\n";
      ++failed;
    }

    // 3g. Desequilibrio AVL (|FE| = 2: 10 -> 20 -> 30)
    writeRawTextFile(badPath, "PAA_AVL_STRUCT_V1\nCOUNT 3\nROOT 0\nNEXT_ID 4\n"
                              "0 1 10 1 -1 1\n1 2 20 1 -1 2\n2 3 30 1 -1 -1\n");
    if (PersistenceManager::loadFromFile(t, badPath, err)) {
      cout << "[FALLO] Debio rechazar archivo con desequilibrio AVL (|FE|=2)\n";
      ++failed;
    }

    // 3h. Extension distinta de .txt rechazada
    if (PersistenceManager::loadFromFile(t, "no_es_txt.json", err)) {
      cout << "[FALLO] Debio rechazar archivo sin extension .txt\n";
      ++failed;
    }

    // Verificar que el arbol original en memoria permanecio intacto
    if (t.getStats().totalNodes != 3 || !t.queryNode(100.0).found ||
        !t.verifyAVLInvariants()) {
      cout << "[FALLO] El arbol en memoria fue alterado tras cargas fallidas\n";
      ++failed;
    }
  }

  std::remove(validPath.c_str());
  std::remove(emptyPath.c_str());
  std::remove(badPath.c_str());

  if (failed == 0) {
    cout << "[OK] Todas las pruebas de la Etapa 6 (C++98) pasaron "
            "correctamente.\n";
  }
  return failed;
}

bool verifyLayoutNoOverlap(const ConsoleTreeCanvas &canvas) {
  for (size_t i = 0; i < canvas.nodeLayouts.size(); ++i) {
    const ConsoleNodeLayout &a = canvas.nodeLayouts[i];
    int startA = a.centerCol - a.labelWidth / 2;
    int endA = startA + a.labelWidth - 1;
    // Verificar que la etiqueta aparece centrada en su fila
    for (int k = 0; k < a.labelWidth; ++k) {
      string expected(1, a.label[static_cast<size_t>(k)]);
      if (canvas
              .grid[static_cast<size_t>(a.row)][static_cast<size_t>(startA + k)]
              .glyph != expected) {
        return false;
      }
    }
    for (size_t j = i + 1; j < canvas.nodeLayouts.size(); ++j) {
      const ConsoleNodeLayout &b = canvas.nodeLayouts[j];
      if (a.row == b.row) {
        int startB = b.centerCol - b.labelWidth / 2;
        int endB = startB + b.labelWidth - 1;
        if (!(endA < startB || endB < startA)) {
          return false;
        }
      }
    }
  }
  return true;
}

int runStage7SelfTests() {
  int failed = 0;

  // Caso 1: Arboles de 1, 7, 15 y 31 nodos (negativos, decimales largos e
  // inactivos)
  {
    const int counts[] = {1, 7, 15, 31};
    for (int cIdx = 0; cIdx < 4; ++cIdx) {
      AVLTree t;
      for (int k = 1; k <= counts[cIdx]; ++k) {
        double v = static_cast<double>(k * 10);
        if (k == 2) {
          v = -999.0;
        } else if (k == 3) {
          v = 12.3456789;
        } else if (k == 4) {
          v = 1.0;
        }
        t.insert(v);
      }
      if (counts[cIdx] >= 7) {
        t.deactivateNode(-999.0);
      }
      vector<SnapshotNode> snap = t.captureSnapshot();
      ConsoleTreeCanvas canvas =
          ConsoleLayoutEngine::computeConsoleTreeLayout(snap, 160, true);
      if (canvas.width <= 0 || canvas.height <= 0 ||
          !verifyLayoutNoOverlap(canvas)) {
        cout << "[FALLO] Layout sin solapamiento para " << counts[cIdx]
             << " nodos\n";
        ++failed;
      }
    }
  }

  // Caso 2: Alineacion exacta de conectores en Unicode y ASCII sobre 7 nodos
  {
    AVLTree t;
    const double vals[] = {50.0, 30.0, 70.0, 20.0, 40.0, 60.0, 80.0};
    for (size_t i = 0; i < 7; ++i) {
      t.insert(vals[i]);
    }
    vector<SnapshotNode> snap = t.captureSnapshot();

    for (int mode = 0; mode < 2; ++mode) {
      bool unicode = (mode == 0);
      ConsoleTreeCanvas canvas =
          ConsoleLayoutEngine::computeConsoleTreeLayout(snap, 140, unicode);
      string expectedTee = "+";
      string expectedVert = "|";
      if (unicode) {
        expectedTee = "\xE2\x94\xB4";
        expectedVert = "\xE2\x94\x82";
      }

      for (size_t i = 0; i < canvas.nodeLayouts.size(); ++i) {
        const ConsoleNodeLayout &p = canvas.nodeLayouts[i];
        if (p.leftChildIdx >= 0 && p.rightChildIdx >= 0) {
          int bRow = p.row + 1;
          int dRow = p.row + 2;
          const ConsoleNodeLayout &lC =
              canvas.nodeLayouts[static_cast<size_t>(p.leftChildIdx)];
          const ConsoleNodeLayout &rC =
              canvas.nodeLayouts[static_cast<size_t>(p.rightChildIdx)];
          if (canvas.grid[static_cast<size_t>(bRow)]
                         [static_cast<size_t>(p.centerCol)]
                             .glyph != expectedTee ||
              canvas.grid[static_cast<size_t>(dRow)]
                         [static_cast<size_t>(lC.centerCol)]
                             .glyph != expectedVert ||
              canvas.grid[static_cast<size_t>(dRow)]
                         [static_cast<size_t>(rC.centerCol)]
                             .glyph != expectedVert) {
            cout << "[FALLO] Alineacion exacta de conectores (unicode=" << mode
                 << ")\n";
            ++failed;
          }
        }
      }
    }
  }

  // Caso 3: Compresion automatica en viewport estrecho (45 cols, 15 nodos)
  {
    AVLTree t;
    for (int i = 1; i <= 15; ++i) {
      t.insert(static_cast<double>(i * 10));
    }
    vector<SnapshotNode> snap = t.captureSnapshot();
    ConsoleTreeCanvas narrow =
        ConsoleLayoutEngine::computeConsoleTreeLayout(snap, 45, true);
    if (narrow.gapUsed != 1 || !narrow.compactUsed) {
      cout << "[FALLO] Compresion automatica en viewport estrecho\n";
      ++failed;
    }
  }

  // Caso 4: Recorridos y estadisticas calculados desde instantanea
  {
    AVLTree t;
    t.insert(50.0);
    t.insert(30.0);
    t.insert(70.0);
    t.insert(20.0);
    t.deactivateNode(30.0);
    vector<SnapshotNode> snap = t.captureSnapshot();

    TreeStats snapStats = ConsoleRenderer::computeStatsFromSnapshot(snap);
    TreeStats treeStats = t.getStats();

    vector<TraversalItem> sPre;
    vector<TraversalItem> sIn;
    vector<TraversalItem> sPost;
    ConsoleRenderer::computeTraversalsFromSnapshot(snap, sPre, sIn, sPost);

    vector<TraversalItem> tPre = t.getPreorder();
    vector<TraversalItem> tIn = t.getInorder();
    vector<TraversalItem> tPost = t.getPostorder();

    bool match = (snapStats.totalNodes == treeStats.totalNodes) &&
                 (snapStats.activeNodes == treeStats.activeNodes) &&
                 (snapStats.inactiveNodes == treeStats.inactiveNodes) &&
                 (snapStats.treeHeight == treeStats.treeHeight) &&
                 (sPre.size() == tPre.size()) && (sIn.size() == tIn.size()) &&
                 (sPost.size() == tPost.size());
    if (match) {
      for (size_t i = 0; i < tPre.size(); ++i) {
        if (sPre[i].value != tPre[i].value ||
            sPre[i].active != tPre[i].active || sIn[i].value != tIn[i].value ||
            sIn[i].active != tIn[i].active ||
            sPost[i].value != tPost[i].value ||
            sPost[i].active != tPost[i].active) {
          match = false;
        }
      }
    }
    if (!match) {
      cout << "[FALLO] Recorridos y estadisticas desde instantanea\n";
      ++failed;
    }
  }

  if (failed == 0) {
    cout << "[OK] Todas las pruebas de la Etapa 7 (C++98) pasaron "
            "correctamente.\n";
  }
  return failed;
}

string parityRotToString98(RotationType::Value r) {
  string s = "NONE";
  if (r == RotationType::LL) {
    s = "LL";
  } else if (r == RotationType::RR) {
    s = "RR";
  } else if (r == RotationType::LR) {
    s = "LR";
  } else if (r == RotationType::RL) {
    s = "RL";
  }
  return s;
}

void printParityReport98(int opIdx, const OperationReport &rep) {
  cout << "OP " << opIdx << " success=" << static_cast<int>(rep.success)
       << " final_rot=" << parityRotToString98(rep.finalRotation)
       << " steps=" << rep.steps.size() << "\n";
  for (size_t s = 0; s < rep.steps.size(); ++s) {
    const OperationStep &st = rep.steps[s];
    cout << "STEP " << opIdx << " " << st.stepIndex
         << " rot=" << parityRotToString98(st.rotationType)
         << " unbal=" << st.unbalancedNodeId << " nodes=" << st.nodes.size()
         << "\n";
    for (size_t n = 0; n < st.nodes.size(); ++n) {
      const SnapshotNode &sn = st.nodes[n];
      cout << "SNODE " << opIdx << " " << st.stepIndex << " id=" << sn.id
           << " val=" << formatForStorage(sn.value) << " h=" << sn.height
           << " bf=" << sn.balanceFactor
           << " active=" << static_cast<int>(sn.active)
           << " parent=" << sn.parentId << " left=" << sn.leftId
           << " right=" << sn.rightId << "\n";
    }
  }
}

int runStage11ParityDump() {
  AVLTree t;
  vector<OperationReport> reps;
  reps.push_back(t.insert(50.0));
  reps.push_back(t.insert(30.0));
  reps.push_back(t.insert(70.0));
  reps.push_back(t.insert(20.0));
  reps.push_back(t.insert(10.0));
  reps.push_back(t.insert(80.0));
  reps.push_back(t.insert(90.0));
  reps.push_back(t.insert(25.0));
  reps.push_back(t.insert(22.0));
  reps.push_back(t.insert(-50.0));
  reps.push_back(t.insert(-100.0));
  reps.push_back(t.insert(-20.0));
  reps.push_back(t.insert(3.141592653589793));
  reps.push_back(t.insert(10.123456789));
  reps.push_back(t.insert(10.123456788));
  reps.push_back(t.insert(-0.0));
  reps.push_back(t.insert(30.0));
  reps.push_back(t.remove(50.0));
  reps.push_back(t.remove(90.0));
  reps.push_back(t.modify(-20.0, -15.0));
  reps.push_back(t.modify(30.0, 30.0));
  reps.push_back(t.deactivateSubtree(70.0));
  reps.push_back(t.reactivateSubtree(70.0));
  reps.push_back(t.deactivateNode(25.0));

  for (size_t k = 0; k < reps.size(); ++k) {
    printParityReport98(static_cast<int>(k), reps[k]);
  }

  string err;
  string tmpPath = "paa_parity_tmp.txt";
  bool sv = PersistenceManager::saveToFile(t, tmpPath, err);
  t.clear();
  bool ld = PersistenceManager::loadFromFile(t, tmpPath, err);
  remove(tmpPath.c_str());

  NodeQueryResult q25 = t.queryNode(25.0);
  OperationReport ins100 = t.insert(100.0);
  bool persistOk = sv && ld && q25.found && (!q25.active) && ins100.success;
  OperationReport rep24 = ins100;
  rep24.success = persistOk;
  printParityReport98(24, rep24);

  TreeStats st = t.getStats();
  cout << "NEXT_ID " << t.getNextNodeId() << "\n";
  cout << "STATS total=" << st.totalNodes << " active=" << st.activeNodes
       << " inactive=" << st.inactiveNodes << " height=" << st.treeHeight
       << " balanced=" << static_cast<int>(t.verifyAVLInvariants()) << "\n";

  vector<TraversalItem> pre = t.getPreorder();
  vector<TraversalItem> in = t.getInorder();
  vector<TraversalItem> post = t.getPostorder();

  cout << "PRE ";
  for (size_t i = 0; i < pre.size(); ++i) {
    if (i > 0) {
      cout << ",";
    }
    cout << formatForStorage(pre[i].value);
  }
  cout << "\nIN ";
  for (size_t i = 0; i < in.size(); ++i) {
    if (i > 0) {
      cout << ",";
    }
    cout << formatForStorage(in[i].value);
  }
  cout << "\nPOST ";
  for (size_t i = 0; i < post.size(); ++i) {
    if (i > 0) {
      cout << ",";
    }
    cout << formatForStorage(post[i].value);
  }
  cout << "\n";

  vector<SnapshotNode> snap = t.captureSnapshot();
  for (size_t i = 0; i < snap.size(); ++i) {
    cout << "NODE id=" << snap[i].id
         << " val=" << formatForStorage(snap[i].value)
         << " h=" << snap[i].height << " bf=" << snap[i].balanceFactor
         << " active=" << static_cast<int>(snap[i].active) << "\n";
  }
  return 0;
}

int main(int argc, char *argv[]) {
  initConsoleEnvironment();

  if (argc > 1 && string(argv[1]) == "--test-stage1") {
    return runStage1SelfTests();
  }
  if (argc > 1 && string(argv[1]) == "--test-stage2") {
    return runStage2SelfTests();
  }
  if (argc > 1 && string(argv[1]) == "--test-stage3") {
    return runStage3SelfTests();
  }
  if (argc > 1 && string(argv[1]) == "--test-stage4") {
    return runStage4SelfTests();
  }
  if (argc > 1 && string(argv[1]) == "--test-stage5") {
    return runStage5SelfTests();
  }
  if (argc > 1 && string(argv[1]) == "--test-stage6") {
    return runStage6SelfTests();
  }
  if (argc > 1 && string(argv[1]) == "--test-stage7") {
    return runStage7SelfTests();
  }
  if (argc > 1 && string(argv[1]) == "--parity-dump") {
    return runStage11ParityDump();
  }

  ConsoleApp app;
  app.run();
  return 0;
}
