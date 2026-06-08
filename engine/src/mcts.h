#ifndef AZUL_ENGINE_MCTS_H
#define AZUL_ENGINE_MCTS_H

#include <memory>
#include <random>
#include <vector>

#include "azul_engine.h"

struct TreeNode {
  int player;
  int action;
  int visit_count = 0;
  double total_reward = 0.0;
  std::vector<TreeNode> children;

  explicit TreeNode(int player, int action) : player(player), action(action) {}

  double UCTValue(int parent_visit_count, double uct_c) const;
};

class MCTSAgent {
 public:
  MCTSAgent(int num_rollouts, double uct_c)
      : num_rollouts_(num_rollouts), uct_c_(uct_c) {}

  int Search(const AzulState& state, int num_simulations);

 private:
  std::unique_ptr<AzulState> SelectLeaf(TreeNode* root, const AzulState& state,
                                        std::vector<TreeNode*>* path);
  std::vector<double> Evaluate(const AzulState& state);

  std::mt19937_64 rng_;
  const int num_rollouts_;
  const double uct_c_;
};

#endif  // AZUL_ENGINE_MCTS_H
