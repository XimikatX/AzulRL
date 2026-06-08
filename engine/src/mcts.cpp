
#include "mcts.h"

#include <memory>

double TreeNode::UCTValue(int parent_visit_count, double uct_c) const {
  return visit_count > 0
             ? total_reward / visit_count +
                   uct_c * std::sqrt(std::log(parent_visit_count) / visit_count)
             : std::numeric_limits<double>::infinity();
}

int MCTSAgent::Search(const AzulState& state, int num_simulations) {
  auto root = std::make_unique<TreeNode>(kChancePlayerId, -1);
  std::vector<TreeNode*> path;

  for (int i = 0; i < num_simulations; ++i) {
    path.clear();

    std::unique_ptr<AzulState> leaf_state =
        SelectLeaf(root.get(), state, &path);
    
    std::vector<double> rewards = Evaluate(*leaf_state);
    while (!path.empty()) {
      TreeNode* node = path.back();
      node->total_reward += rewards[node->player];
      node->visit_count++;
      path.pop_back();
    }
  }

  return std::ranges::max_element(
             root->children,
             [](const TreeNode& left, const TreeNode& right) {
               return left.visit_count < right.visit_count;
             })
      ->action;
}

std::unique_ptr<AzulState> MCTSAgent::SelectLeaf(TreeNode* root,
                                                 const AzulState& state,
                                                 std::vector<TreeNode*>* path) {
  std::unique_ptr<AzulState> cur_state = state.Clone();
  TreeNode* cur_node = root;
  path->push_back(root);
  while (!cur_state->IsTerminal() && !cur_state->IsChanceNode() &&
         cur_node->visit_count > 0) {
    if (cur_node->children.empty()) {
      std::vector<int> legal_actions =
          cur_state->LegalActions(cur_state->current_player());
      std::ranges::shuffle(legal_actions, rng_);
      cur_node->children.reserve(legal_actions.size());
      for (int action : legal_actions) {
        cur_node->children.emplace_back(cur_state->current_player(), action);
      }
    }

    TreeNode* child = nullptr;
    double max_value = -std::numeric_limits<double>::infinity();
    for (TreeNode& node : cur_node->children) {
      double val = node.UCTValue(cur_node->visit_count, uct_c_);
      if (val > max_value) {
        max_value = val;
        child = &node;
      }
    }

    path->push_back(child);
    cur_state->ApplyAction(child->action);
    cur_node = child;
  }

  return cur_state;
}

std::vector<double> MCTSAgent::Evaluate(const AzulState& state) {
  std::vector<double> results(state.num_players(), 0.0);

  for (int i = 0; i < num_rollouts_; ++i) {
    std::unique_ptr<AzulState> cur_state = state.Clone();
    cur_state->SeedRNG(rng_());

    while (!cur_state->IsTerminal()) {
      if (cur_state->IsChanceNode()) {
        cur_state->ApplyAction(0);
        continue;
      }

      std::vector<int> legal_actions =
          cur_state->LegalActions(cur_state->current_player());
      auto [pivot, _] = std::ranges::stable_partition(
          legal_actions,
          [&](int action) { return action % kNumLines != kFloorLineId; });

      int selected_action = -1;
      if (pivot != legal_actions.begin()) {
        std::sample(legal_actions.begin(), pivot, &selected_action, 1, rng_);
      } else {
        std::ranges::sample(legal_actions, &selected_action, 1, rng_);
      }

      cur_state->ApplyAction(selected_action);
    }

    std::vector<double> rewards = cur_state->Rewards();
    for (int player = 0; player < results.size(); ++player) {
      results[player] += rewards[player];
    }
  }

  for (double& result : results) result /= num_rollouts_;
  return results;
}
