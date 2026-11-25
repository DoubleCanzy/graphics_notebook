#include <iostream>
#include <vector>
#include <algorithm>

using namespace std;

// 定义一个结构体表示K-D树的节点
struct KDNode {
    int index;  // 点的编号
    vector<int> point;  // 点的坐标
    KDNode* left;
    KDNode* right;

    KDNode(int idx, vector<int>& pt) : index(idx), point(pt), left(nullptr), right(nullptr) {}
};

// 比较器，用于在指定维度上排序点
struct Compare {
    int dim;
    Compare(int dimension) : dim(dimension) {}
    bool operator()(const pair<vector<int>, int>& a, const pair<vector<int>, int>& b) const {
        return a.first[dim] < b.first[dim];
    }
};

// 构建K-D树的递归函数
KDNode* buildKDTree(vector<pair<vector<int>, int>>& points, int depth) {
    if (points.empty()) {
        return nullptr;
    }

    int dim = depth % 3;  // 当前划分维度
    int medianIdx = points.size() / 2;
    nth_element(points.begin(), points.begin() + medianIdx, points.end(), Compare(dim));

    // 选择中位点
    auto medianPoint = points[medianIdx];
    KDNode* node = new KDNode(medianPoint.second, medianPoint.first);

    // 划分左右子树
    vector<pair<vector<int>, int>> leftPoints(points.begin(), points.begin() + medianIdx);
    vector<pair<vector<int>, int>> rightPoints(points.begin() + medianIdx + 1, points.end());

    node->left = buildKDTree(leftPoints, depth + 1);
    node->right = buildKDTree(rightPoints, depth + 1);

    return node;
}

// 先序遍历K-D树的递归函数
void preOrderTraversal(KDNode* node, vector<int>& result) {
    if (node == nullptr) {
        return;
    }
    result.push_back(node->index);
    preOrderTraversal(node->left, result);
    preOrderTraversal(node->right, result);
}

int main() {
    int N;
    cin >> N;
    vector<pair<vector<int>, int>> points(N);
    for (int i = 0; i < N; ++i) {
        vector<int> point(3);
        cin >> point[0] >> point[1] >> point[2];
        points[i] = make_pair(point, i + 1);  // 将点的坐标和编号一起存储
    }

    // 构建K-D树
    KDNode* root = buildKDTree(points, 0);

    // 先序遍历K-D树
    vector<int> result;
    preOrderTraversal(root, result);

    // 输出结果
    for (int idx : result) {
        cout << idx << " ";
    }
    cout << endl;

    return 0;
}
