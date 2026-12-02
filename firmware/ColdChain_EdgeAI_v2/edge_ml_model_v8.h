#ifndef EDGE_ML_MODEL_V8_H
#define EDGE_ML_MODEL_V8_H

#include <math.h>

/*
  Edge-AI Predictive Cold-Chain Monitor — Bidirectional GBDT Model v8
  ===================================================================
  Trained on real Nepal WHO vaccine-carrier field logs (Mendeley Data
  DOI: 10.17632/j277dvs69g.1, 10-minute LogTag TRIX-8 inside-carrier CSVs).
  Split: strict file-grouped holdout (215 train files / 53 held-out test files).
  HEAT   (>=8.0 C within 60 min): 20 trees (602 nodes), held-out ROC-AUC=0.8833, F1=0.6261 (thr=0.69)
  FREEZE (<=2.0 C within 60 min): 20 trees (588 nodes), held-out ROC-AUC=0.9495, F1=0.6955 (thr=0.6)
  Zero external ML dependencies — pure C99/C++ float arithmetic for ESP32.
*/

static const float EDGE_ML_V8_HEAT_THRESHOLD = 0.690f;
static const float EDGE_ML_V8_FREEZE_THRESHOLD = 0.600f;

static inline float edge_ml_v8_sigmoid(float x) {
  if (x < -20.0f) x = -20.0f;
  if (x > 20.0f) x = 20.0f;
  return 1.0f / (1.0f + expf(-x));
}

static inline float edge_ml_v8_heat_tree_0(const float f[10]) {
  if (f[7] <= 1.3000f) {
    if (f[6] <= 0.0000f) {
      if (f[9] <= -0.0025f) {
        return 1.526986f;
      } else {
        if (f[7] <= 0.7000f) {
          return 0.216050f;
        } else {
          return -1.012788f;
        }
      }
    } else {
      if (f[7] <= 0.7000f) {
        if (f[2] <= 0.0980f) {
          return 3.571418f;
        } else {
          return 4.875485f;
        }
      } else {
        if (f[2] <= 0.1855f) {
          return 0.373669f;
        } else {
          return 4.253003f;
        }
      }
    }
  } else {
    if (f[2] <= 0.2449f) {
      if (f[2] <= 0.0490f) {
        if (f[1] <= 5.6400f) {
          return -1.033871f;
        } else {
          return -0.383635f;
        }
      } else {
        if (f[9] <= -0.0075f) {
          return 0.984250f;
        } else {
          return -0.380934f;
        }
      }
    } else {
      if (f[4] <= 0.2000f) {
        if (f[6] <= 0.0000f) {
          return 0.000527f;
        } else {
          return 0.951116f;
        }
      } else {
        if (f[7] <= 3.5000f) {
          return 2.933918f;
        } else {
          return 0.931716f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_1(const float f[10]) {
  if (f[0] <= 6.7000f) {
    if (f[2] <= 0.0748f) {
      if (f[1] <= 5.6400f) {
        if (f[2] <= 0.0000f) {
          return -1.081821f;
        } else {
          return -0.844566f;
        }
      } else {
        if (f[8] <= 0.0000f) {
          return -0.001672f;
        } else {
          return -0.582320f;
        }
      }
    } else {
      if (f[5] <= 0.3000f) {
        if (f[9] <= 0.0050f) {
          return -0.288907f;
        } else {
          return 0.694314f;
        }
      } else {
        if (f[0] <= 5.7000f) {
          return 0.666511f;
        } else {
          return 1.971883f;
        }
      }
    }
  } else {
    if (f[6] <= 0.0000f) {
      if (f[9] <= -0.0025f) {
        return 1.183755f;
      } else {
        if (f[0] <= 7.3000f) {
          return -0.840690f;
        } else {
          return 0.191920f;
        }
      }
    } else {
      if (f[0] <= 7.3000f) {
        if (f[2] <= 0.1414f) {
          return 0.083077f;
        } else {
          return 2.453234f;
        }
      } else {
        if (f[3] <= 0.0025f) {
          return 1.953099f;
        } else {
          return 2.942228f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_2(const float f[10]) {
  if (f[0] <= 6.7000f) {
    if (f[2] <= 0.0748f) {
      if (f[1] <= 5.6400f) {
        if (f[2] <= 0.0000f) {
          return -1.039181f;
        } else {
          return -0.791267f;
        }
      } else {
        if (f[0] <= 5.7000f) {
          return 0.409763f;
        } else {
          return -0.376336f;
        }
      }
    } else {
      if (f[4] <= 0.2000f) {
        if (f[9] <= 0.0050f) {
          return -0.231158f;
        } else {
          return 0.544984f;
        }
      } else {
        if (f[2] <= 0.3970f) {
          return 0.556727f;
        } else {
          return 1.741009f;
        }
      }
    }
  } else {
    if (f[6] <= 0.0000f) {
      if (f[0] <= 7.3000f) {
        if (f[9] <= -0.0025f) {
          return 0.141368f;
        } else {
          return -0.789756f;
        }
      } else {
        if (f[3] <= -0.0025f) {
          return 1.448254f;
        } else {
          return 0.189040f;
        }
      }
    } else {
      if (f[0] <= 7.3000f) {
        if (f[2] <= 0.1414f) {
          return 0.071158f;
        } else {
          return 1.860988f;
        }
      } else {
        if (f[5] <= 0.1000f) {
          return 1.766642f;
        } else {
          return 2.317647f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_3(const float f[10]) {
  if (f[0] <= 6.7000f) {
    if (f[2] <= 0.0748f) {
      if (f[2] <= 0.0000f) {
        if (f[1] <= 5.6400f) {
          return -0.999865f;
        } else {
          return -0.388018f;
        }
      } else {
        if (f[1] <= 5.2800f) {
          return -0.753106f;
        } else {
          return -0.253892f;
        }
      }
    } else {
      if (f[9] <= -0.0075f) {
        if (f[7] <= 5.0000f) {
          return 1.035643f;
        } else {
          return -0.076842f;
        }
      } else {
        if (f[2] <= 0.3970f) {
          return -0.233160f;
        } else {
          return 0.745008f;
        }
      }
    }
  } else {
    if (f[6] <= 0.0000f) {
      if (f[7] <= 0.7000f) {
        if (f[3] <= -0.0025f) {
          return 1.040848f;
        } else {
          return 0.172572f;
        }
      } else {
        if (f[9] <= -0.0025f) {
          return 0.111563f;
        } else {
          return -0.884451f;
        }
      }
    } else {
      if (f[7] <= 0.7000f) {
        if (f[2] <= 0.0748f) {
          return 1.223773f;
        } else {
          return 1.823144f;
        }
      } else {
        if (f[2] <= 0.1855f) {
          return 0.120643f;
        } else {
          return 1.713784f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_4(const float f[10]) {
  if (f[7] <= 1.3000f) {
    if (f[6] <= 0.0000f) {
      if (f[0] <= 7.3000f) {
        if (f[9] <= -0.0025f) {
          return 0.097435f;
        } else {
          return -0.697288f;
        }
      } else {
        if (f[3] <= -0.0025f) {
          return 0.984593f;
        } else {
          return 0.136278f;
        }
      }
    } else {
      if (f[0] <= 7.3000f) {
        if (f[2] <= 0.1855f) {
          return 0.207124f;
        } else {
          return 1.490164f;
        }
      } else {
        if (f[5] <= 0.1000f) {
          return 1.205357f;
        } else {
          return 1.697406f;
        }
      }
    }
  } else {
    if (f[2] <= 0.0490f) {
      if (f[2] <= 0.0000f) {
        if (f[1] <= 5.6400f) {
          return -0.962771f;
        } else {
          return -0.349960f;
        }
      } else {
        if (f[1] <= 5.2800f) {
          return -0.728065f;
        } else {
          return -0.230441f;
        }
      }
    } else {
      if (f[2] <= 0.2449f) {
        if (f[7] <= 5.0000f) {
          return -0.320232f;
        } else {
          return 0.331732f;
        }
      } else {
        if (f[5] <= -0.1000f) {
          return 0.113262f;
        } else {
          return 0.874662f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_5(const float f[10]) {
  if (f[7] <= 1.3000f) {
    if (f[5] <= 0.1000f) {
      if (f[0] <= 7.3000f) {
        if (f[2] <= 0.1166f) {
          return -0.234148f;
        } else {
          return 0.509632f;
        }
      } else {
        if (f[3] <= 0.0025f) {
          return 0.541732f;
        } else {
          return 1.200759f;
        }
      }
    } else {
      if (f[0] <= 7.3000f) {
        if (f[2] <= 0.1855f) {
          return 0.288722f;
        } else {
          return 1.327473f;
        }
      } else {
        return 1.523905f;
      }
    }
  } else {
    if (f[2] <= 0.0490f) {
      if (f[2] <= 0.0000f) {
        if (f[1] <= 5.6400f) {
          return -0.927048f;
        } else {
          return -0.314851f;
        }
      } else {
        if (f[1] <= 5.2800f) {
          return -0.680280f;
        } else {
          return -0.203475f;
        }
      }
    } else {
      if (f[9] <= -0.0075f) {
        if (f[7] <= 4.7000f) {
          return 0.802847f;
        } else {
          return 0.029849f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return -0.234689f;
        } else {
          return 0.467322f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_6(const float f[10]) {
  if (f[7] <= 1.9000f) {
    if (f[0] <= 7.3000f) {
      if (f[5] <= 0.3000f) {
        if (f[9] <= -0.0075f) {
          return 1.726891f;
        } else {
          return -0.083481f;
        }
      } else {
        if (f[4] <= 0.1000f) {
          return 0.460126f;
        } else {
          return 1.321525f;
        }
      }
    } else {
      if (f[3] <= 0.0025f) {
        if (f[9] <= -0.0025f) {
          return 1.307105f;
        } else {
          return 0.332717f;
        }
      } else {
        if (f[5] <= 0.1000f) {
          return 1.060849f;
        } else {
          return 1.396635f;
        }
      }
    }
  } else {
    if (f[2] <= 0.0490f) {
      if (f[2] <= 0.0000f) {
        if (f[1] <= 5.6400f) {
          return -0.892035f;
        } else {
          return -0.430231f;
        }
      } else {
        if (f[1] <= 5.2800f) {
          return -0.633549f;
        } else {
          return -0.117237f;
        }
      }
    } else {
      if (f[9] <= -0.0075f) {
        if (f[7] <= 5.0000f) {
          return 0.543115f;
        } else {
          return -0.114366f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return -0.254864f;
        } else {
          return 0.341118f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_7(const float f[10]) {
  if (f[7] <= 1.3000f) {
    if (f[6] <= 0.0000f) {
      if (f[5] <= -0.1000f) {
        return -0.758800f;
      } else {
        if (f[9] <= -0.0025f) {
          return 1.007712f;
        } else {
          return -0.158150f;
        }
      }
    } else {
      if (f[2] <= 0.1166f) {
        if (f[1] <= 7.2000f) {
          return -0.176275f;
        } else {
          return 0.868714f;
        }
      } else {
        if (f[0] <= 7.3000f) {
          return 0.918245f;
        } else {
          return 1.304496f;
        }
      }
    }
  } else {
    if (f[2] <= 0.0490f) {
      if (f[2] <= 0.0000f) {
        if (f[1] <= 5.6400f) {
          return -0.857221f;
        } else {
          return -0.251202f;
        }
      } else {
        if (f[1] <= 5.2800f) {
          return -0.587841f;
        } else {
          return -0.166267f;
        }
      }
    } else {
      if (f[4] <= 0.2000f) {
        if (f[9] <= 0.0050f) {
          return -0.169723f;
        } else {
          return 0.311475f;
        }
      } else {
        if (f[0] <= 5.7000f) {
          return 0.306719f;
        } else {
          return 0.976463f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_8(const float f[10]) {
  if (f[7] <= 1.3000f) {
    if (f[6] <= 0.5000f) {
      if (f[6] <= 0.0000f) {
        if (f[7] <= 0.7000f) {
          return 0.179351f;
        } else {
          return -0.526144f;
        }
      } else {
        if (f[1] <= 7.2000f) {
          return 0.282856f;
        } else {
          return 0.733583f;
        }
      }
    } else {
      if (f[7] <= 0.7000f) {
        if (f[9] <= 0.0050f) {
          return 1.215129f;
        } else {
          return 0.709410f;
        }
      } else {
        if (f[2] <= 0.1855f) {
          return -0.051000f;
        } else {
          return 0.997522f;
        }
      }
    }
  } else {
    if (f[2] <= 0.0490f) {
      if (f[2] <= 0.0000f) {
        if (f[1] <= 5.6400f) {
          return -0.822219f;
        } else {
          return -0.224388f;
        }
      } else {
        if (f[3] <= 0.0000f) {
          return -0.288851f;
        } else {
          return -0.598420f;
        }
      }
    } else {
      if (f[2] <= 0.2449f) {
        if (f[7] <= 5.0000f) {
          return -0.246483f;
        } else {
          return 0.335367f;
        }
      } else {
        if (f[0] <= 3.6000f) {
          return -0.176091f;
        } else {
          return 0.458410f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_9(const float f[10]) {
  if (f[0] <= 6.1000f) {
    if (f[2] <= 0.0490f) {
      if (f[2] <= 0.0000f) {
        if (f[0] <= 4.5000f) {
          return -0.802060f;
        } else {
          return -0.551110f;
        }
      } else {
        if (f[1] <= 5.2800f) {
          return -0.505255f;
        } else {
          return -0.008118f;
        }
      }
    } else {
      if (f[9] <= -0.0025f) {
        if (f[4] <= 0.2000f) {
          return 0.113244f;
        } else {
          return 0.464329f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return -0.280981f;
        } else {
          return 0.224244f;
        }
      }
    }
  } else {
    if (f[5] <= 0.1000f) {
      if (f[0] <= 7.3000f) {
        if (f[9] <= -0.0075f) {
          return 1.172297f;
        } else {
          return -0.158367f;
        }
      } else {
        if (f[3] <= 0.0025f) {
          return 0.260337f;
        } else {
          return 0.766392f;
        }
      }
    } else {
      if (f[7] <= 0.7000f) {
        if (f[2] <= 0.1166f) {
          return 0.779299f;
        } else {
          return 1.152254f;
        }
      } else {
        if (f[2] <= 0.1855f) {
          return -0.078317f;
        } else {
          return 0.919031f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_10(const float f[10]) {
  if (f[7] <= 1.9000f) {
    if (f[6] <= 0.7500f) {
      if (f[0] <= 7.3000f) {
        if (f[9] <= -0.0075f) {
          return 0.952072f;
        } else {
          return -0.204975f;
        }
      } else {
        if (f[3] <= 0.0025f) {
          return 0.273291f;
        } else {
          return 0.856035f;
        }
      }
    } else {
      if (f[0] <= 7.3000f) {
        if (f[2] <= 0.1855f) {
          return 0.127589f;
        } else {
          return 0.941947f;
        }
      } else {
        return 1.171194f;
      }
    }
  } else {
    if (f[2] <= 0.0490f) {
      if (f[2] <= 0.0000f) {
        if (f[0] <= 4.5000f) {
          return -0.766811f;
        } else {
          return -0.509697f;
        }
      } else {
        if (f[3] <= 0.0000f) {
          return -0.225888f;
        } else {
          return -0.524416f;
        }
      }
    } else {
      if (f[9] <= -0.0075f) {
        if (f[7] <= 5.0000f) {
          return 0.373371f;
        } else {
          return -0.111516f;
        }
      } else {
        if (f[0] <= 2.9000f) {
          return 0.205000f;
        } else {
          return -0.182866f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_11(const float f[10]) {
  if (f[0] <= 6.7000f) {
    if (f[2] <= 0.0490f) {
      if (f[2] <= 0.0000f) {
        if (f[1] <= 5.6400f) {
          return -0.714412f;
        } else {
          return -0.110923f;
        }
      } else {
        if (f[3] <= 0.0000f) {
          return -0.177347f;
        } else {
          return -0.479640f;
        }
      }
    } else {
      if (f[9] <= -0.0025f) {
        if (f[4] <= 0.2000f) {
          return 0.093565f;
        } else {
          return 0.453773f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return -0.213801f;
        } else {
          return 0.243457f;
        }
      }
    }
  } else {
    if (f[2] <= 0.1166f) {
      if (f[1] <= 7.2000f) {
        if (f[3] <= 0.0050f) {
          return -0.006647f;
        } else {
          return -0.731645f;
        }
      } else {
        if (f[3] <= 0.0050f) {
          return 0.289588f;
        } else {
          return 0.769605f;
        }
      }
    } else {
      if (f[0] <= 7.3000f) {
        if (f[6] <= 0.0000f) {
          return -0.215226f;
        } else {
          return 0.619579f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return 1.095339f;
        } else {
          return 0.360256f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_12(const float f[10]) {
  if (f[7] <= 1.9000f) {
    if (f[6] <= 0.7500f) {
      if (f[7] <= 0.7000f) {
        if (f[3] <= 0.0025f) {
          return 0.193040f;
        } else {
          return 0.625174f;
        }
      } else {
        if (f[9] <= -0.0075f) {
          return 0.768045f;
        } else {
          return -0.174254f;
        }
      }
    } else {
      if (f[0] <= 7.3000f) {
        if (f[2] <= 0.1855f) {
          return 0.046926f;
        } else {
          return 0.813686f;
        }
      } else {
        return 1.089437f;
      }
    }
  } else {
    if (f[2] <= 0.0490f) {
      if (f[2] <= 0.0000f) {
        if (f[0] <= 4.5000f) {
          return -0.694854f;
        } else {
          return -0.422128f;
        }
      } else {
        if (f[1] <= 5.2800f) {
          return -0.395513f;
        } else {
          return 0.122890f;
        }
      }
    } else {
      if (f[9] <= -0.0025f) {
        if (f[3] <= 0.0150f) {
          return 0.084003f;
        } else {
          return 0.347857f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return -0.209783f;
        } else {
          return 0.167776f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_13(const float f[10]) {
  if (f[7] <= 0.7000f) {
    if (f[6] <= 0.5000f) {
      if (f[9] <= -0.0025f) {
        if (f[2] <= 0.0748f) {
          return 0.402040f;
        } else {
          return 0.769300f;
        }
      } else {
        if (f[3] <= 0.0000f) {
          return -0.168699f;
        } else {
          return 0.356032f;
        }
      }
    } else {
      if (f[9] <= 0.0050f) {
        if (f[2] <= 0.1166f) {
          return 0.633715f;
        } else {
          return 1.004555f;
        }
      } else {
        return 0.348702f;
      }
    }
  } else {
    if (f[2] <= 0.0490f) {
      if (f[2] <= 0.0000f) {
        if (f[0] <= 4.5000f) {
          return -0.657332f;
        } else {
          return -0.387180f;
        }
      } else {
        if (f[0] <= 2.9000f) {
          return -0.153069f;
        } else {
          return -0.357847f;
        }
      }
    } else {
      if (f[5] <= 0.3000f) {
        if (f[9] <= -0.0075f) {
          return 0.283862f;
        } else {
          return -0.073763f;
        }
      } else {
        if (f[7] <= 2.3000f) {
          return 0.544470f;
        } else {
          return 0.021948f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_14(const float f[10]) {
  if (f[0] <= 6.7000f) {
    if (f[2] <= 0.0490f) {
      if (f[2] <= 0.0000f) {
        if (f[1] <= 5.6400f) {
          return -0.600834f;
        } else {
          return -0.012004f;
        }
      } else {
        if (f[3] <= 0.0000f) {
          return -0.075120f;
        } else {
          return -0.382077f;
        }
      }
    } else {
      if (f[2] <= 0.3970f) {
        if (f[0] <= 2.9000f) {
          return 0.200441f;
        } else {
          return -0.118247f;
        }
      } else {
        if (f[7] <= 3.9000f) {
          return 0.390120f;
        } else {
          return -0.065552f;
        }
      }
    }
  } else {
    if (f[2] <= 0.1166f) {
      if (f[1] <= 7.2000f) {
        if (f[3] <= 0.0050f) {
          return 0.039548f;
        } else {
          return -0.698087f;
        }
      } else {
        if (f[3] <= 0.0050f) {
          return 0.176327f;
        } else {
          return 0.606211f;
        }
      }
    } else {
      if (f[0] <= 7.3000f) {
        if (f[6] <= 0.0000f) {
          return -0.210677f;
        } else {
          return 0.465520f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return 0.978624f;
        } else {
          return 0.206544f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_15(const float f[10]) {
  if (f[7] <= 0.7000f) {
    if (f[6] <= 0.5000f) {
      if (f[9] <= -0.0025f) {
        if (f[2] <= 0.0748f) {
          return 0.336032f;
        } else {
          return 0.657606f;
        }
      } else {
        if (f[3] <= 0.0000f) {
          return -0.171632f;
        } else {
          return 0.278472f;
        }
      }
    } else {
      if (f[6] <= 0.7500f) {
        if (f[1] <= 7.2000f) {
          return 0.124313f;
        } else {
          return 0.729803f;
        }
      } else {
        if (f[1] <= 7.2000f) {
          return 0.785743f;
        } else {
          return 1.043456f;
        }
      }
    }
  } else {
    if (f[2] <= 0.0490f) {
      if (f[2] <= 0.0000f) {
        if (f[0] <= 4.5000f) {
          return -0.581821f;
        } else {
          return -0.319614f;
        }
      } else {
        if (f[0] <= 2.9000f) {
          return -0.107058f;
        } else {
          return -0.295282f;
        }
      }
    } else {
      if (f[6] <= 0.0000f) {
        if (f[1] <= 3.0000f) {
          return 0.466125f;
        } else {
          return -0.270811f;
        }
      } else {
        if (f[3] <= 0.0025f) {
          return 0.598493f;
        } else {
          return 0.017815f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_16(const float f[10]) {
  if (f[0] <= 5.7000f) {
    if (f[2] <= 0.0748f) {
      if (f[1] <= 5.6400f) {
        if (f[7] <= 5.3000f) {
          return -0.414667f;
        } else {
          return -0.195158f;
        }
      } else {
        return 0.955751f;
      }
    } else {
      if (f[6] <= 0.5000f) {
        if (f[1] <= 3.5000f) {
          return 0.265529f;
        } else {
          return -0.068527f;
        }
      } else {
        if (f[0] <= 3.8000f) {
          return -0.795195f;
        } else {
          return -0.058837f;
        }
      }
    }
  } else {
    if (f[6] <= 0.7500f) {
      if (f[6] <= 0.0000f) {
        if (f[5] <= -0.1000f) {
          return -0.609085f;
        } else {
          return 0.040343f;
        }
      } else {
        if (f[1] <= 7.2000f) {
          return 0.115365f;
        } else {
          return 0.398153f;
        }
      }
    } else {
      if (f[7] <= 0.7000f) {
        if (f[1] <= 7.2000f) {
          return 0.737404f;
        } else {
          return 1.018842f;
        }
      } else {
        if (f[2] <= 0.2449f) {
          return -0.047921f;
        } else {
          return 0.719334f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_17(const float f[10]) {
  if (f[0] <= 5.7000f) {
    if (f[2] <= 0.0000f) {
      if (f[0] <= 4.5000f) {
        if (f[1] <= 2.7200f) {
          return -0.376959f;
        } else {
          return -0.601866f;
        }
      } else {
        if (f[7] <= 3.0000f) {
          return -0.319071f;
        } else {
          return -0.108462f;
        }
      }
    } else {
      if (f[6] <= 0.7500f) {
        if (f[2] <= 0.0748f) {
          return -0.201010f;
        } else {
          return 0.019309f;
        }
      } else {
        if (f[0] <= 4.1000f) {
          return -0.823538f;
        } else {
          return -0.198471f;
        }
      }
    }
  } else {
    if (f[6] <= 0.7500f) {
      if (f[6] <= 0.0000f) {
        if (f[5] <= -0.1000f) {
          return -0.557497f;
        } else {
          return 0.034688f;
        }
      } else {
        if (f[2] <= 0.1166f) {
          return 0.114419f;
        } else {
          return 0.403070f;
        }
      }
    } else {
      if (f[0] <= 7.3000f) {
        if (f[2] <= 0.1855f) {
          return -0.142034f;
        } else {
          return 0.580410f;
        }
      } else {
        if (f[9] <= 0.0025f) {
          return 0.983174f;
        } else {
          return 0.577693f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_18(const float f[10]) {
  if (f[7] <= 0.7000f) {
    if (f[6] <= 0.5000f) {
      if (f[9] <= -0.0025f) {
        if (f[2] <= 0.0748f) {
          return 0.247214f;
        } else {
          return 0.564749f;
        }
      } else {
        if (f[9] <= 0.0025f) {
          return 0.024386f;
        } else {
          return 0.509310f;
        }
      }
    } else {
      if (f[9] <= 0.0050f) {
        if (f[6] <= 0.7500f) {
          return 0.556971f;
        } else {
          return 0.886520f;
        }
      } else {
        return 0.097865f;
      }
    }
  } else {
    if (f[2] <= 0.0000f) {
      if (f[0] <= 3.3000f) {
        if (f[1] <= 2.7200f) {
          return -0.342566f;
        } else {
          return -0.799103f;
        }
      } else {
        if (f[0] <= 3.5000f) {
          return 0.024367f;
        } else {
          return -0.413603f;
        }
      }
    } else {
      if (f[2] <= 0.2449f) {
        if (f[7] <= 5.1000f) {
          return -0.143312f;
        } else {
          return 0.161365f;
        }
      } else {
        if (f[0] <= 3.6000f) {
          return -0.228386f;
        } else {
          return 0.259577f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_heat_tree_19(const float f[10]) {
  if (f[0] <= 5.7000f) {
    if (f[2] <= 0.0000f) {
      if (f[7] <= 4.6000f) {
        if (f[0] <= 3.6000f) {
          return -0.035262f;
        } else {
          return -0.418611f;
        }
      } else {
        if (f[1] <= 2.7200f) {
          return -0.309916f;
        } else {
          return -0.770841f;
        }
      }
    } else {
      if (f[9] <= -0.0025f) {
        if (f[7] <= 5.7000f) {
          return 0.100411f;
        } else {
          return -0.439817f;
        }
      } else {
        if (f[0] <= 2.9000f) {
          return 0.057325f;
        } else {
          return -0.189821f;
        }
      }
    }
  } else {
    if (f[6] <= 0.7500f) {
      if (f[6] <= 0.0000f) {
        if (f[5] <= -0.1000f) {
          return -0.518295f;
        } else {
          return 0.038866f;
        }
      } else {
        if (f[9] <= -0.0075f) {
          return 0.472277f;
        } else {
          return 0.123427f;
        }
      }
    } else {
      if (f[0] <= 7.3000f) {
        if (f[2] <= 0.1855f) {
          return -0.130424f;
        } else {
          return 0.491255f;
        }
      } else {
        if (f[9] <= 0.0025f) {
          return 0.937422f;
        } else {
          return 0.502726f;
        }
      }
    }
  }
}

static inline float edge_ml_v8_heat_probability(const float f[10]) {
  for (int i = 0; i < 10; ++i) { if (!isfinite(f[i])) return 0.0f; }
  float raw = -1.428448f;
  raw += 0.1400f * edge_ml_v8_heat_tree_0(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_1(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_2(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_3(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_4(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_5(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_6(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_7(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_8(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_9(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_10(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_11(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_12(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_13(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_14(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_15(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_16(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_17(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_18(f);
  raw += 0.1400f * edge_ml_v8_heat_tree_19(f);
  return edge_ml_v8_sigmoid(raw);
}

static inline float edge_ml_v8_freeze_tree_0(const float f[10]) {
  if (f[0] <= 2.1000f) {
    if (f[3] <= 0.0000f) {
      if (f[2] <= 0.0000f) {
        return 4.499324f;
      } else {
        return 5.186906f;
      }
    } else {
      return 2.074784f;
    }
  } else {
    if (f[2] <= 0.3970f) {
      if (f[0] <= 2.3000f) {
        if (f[2] <= 0.0748f) {
          return -0.434681f;
        } else {
          return 3.946254f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return -0.919253f;
        } else {
          return 0.528633f;
        }
      }
    } else {
      if (f[0] <= 3.1000f) {
        if (f[4] <= -0.2000f) {
          return 4.944909f;
        } else {
          return 2.776157f;
        }
      } else {
        if (f[8] <= 0.0000f) {
          return 0.295989f;
        } else {
          return 1.712836f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_1(const float f[10]) {
  if (f[0] <= 2.1000f) {
    if (f[3] <= 0.0000f) {
      if (f[2] <= 0.0748f) {
        if (f[5] <= -0.1000f) {
          return 1.549367f;
        } else {
          return 2.713596f;
        }
      } else {
        return 3.125438f;
      }
    } else {
      if (f[9] <= 0.0000f) {
        return 1.796197f;
      } else {
        return 0.983109f;
      }
    }
  } else {
    if (f[4] <= -0.2000f) {
      if (f[0] <= 3.1000f) {
        if (f[0] <= 2.9000f) {
          return 3.113406f;
        } else {
          return 1.925014f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return -0.222014f;
        } else {
          return 1.770562f;
        }
      }
    } else {
      if (f[2] <= 0.0748f) {
        if (f[0] <= 2.3000f) {
          return -0.390825f;
        } else {
          return -1.013854f;
        }
      } else {
        if (f[1] <= 3.1000f) {
          return 1.381185f;
        } else {
          return -0.662397f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_2(const float f[10]) {
  if (f[0] <= 2.1000f) {
    if (f[3] <= 0.0000f) {
      if (f[2] <= 0.0748f) {
        if (f[5] <= -0.1000f) {
          return 1.253420f;
        } else {
          return 2.026317f;
        }
      } else {
        return 2.343706f;
      }
    } else {
      if (f[5] <= 0.0000f) {
        return 0.804003f;
      } else {
        return 1.384293f;
      }
    }
  } else {
    if (f[2] <= 0.2449f) {
      if (f[0] <= 2.3000f) {
        if (f[6] <= 0.0000f) {
          return -0.674827f;
        } else {
          return 1.761875f;
        }
      } else {
        if (f[3] <= 0.0050f) {
          return -0.928998f;
        } else {
          return -0.363530f;
        }
      }
    } else {
      if (f[0] <= 3.5000f) {
        if (f[0] <= 2.6000f) {
          return 2.558182f;
        } else {
          return 1.616212f;
        }
      } else {
        if (f[2] <= 0.3970f) {
          return -0.683268f;
        } else {
          return 0.633809f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_3(const float f[10]) {
  if (f[0] <= 2.3000f) {
    if (f[0] <= 2.1000f) {
      if (f[6] <= 0.0000f) {
        if (f[9] <= 0.0000f) {
          return 1.571333f;
        } else {
          return 0.418059f;
        }
      } else {
        if (f[9] <= 0.0025f) {
          return 1.925828f;
        } else {
          return 1.477992f;
        }
      }
    } else {
      if (f[6] <= 0.0000f) {
        if (f[2] <= 0.0400f) {
          return -0.900563f;
        } else {
          return 0.217926f;
        }
      } else {
        if (f[2] <= 0.0490f) {
          return 0.587839f;
        } else {
          return 1.898172f;
        }
      }
    }
  } else {
    if (f[2] <= 0.2449f) {
      if (f[3] <= 0.0050f) {
        if (f[9] <= 0.0050f) {
          return -0.910713f;
        } else {
          return 0.318012f;
        }
      } else {
        if (f[1] <= 3.5000f) {
          return 0.599703f;
        } else {
          return -0.689841f;
        }
      }
    } else {
      if (f[8] <= 0.0000f) {
        if (f[9] <= 0.0050f) {
          return -0.615052f;
        } else {
          return 0.840967f;
        }
      } else {
        if (f[0] <= 3.1000f) {
          return 1.712550f;
        } else {
          return 0.753484f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_4(const float f[10]) {
  if (f[0] <= 2.3000f) {
    if (f[0] <= 2.1000f) {
      if (f[2] <= 0.0748f) {
        if (f[3] <= 0.0000f) {
          return 1.375135f;
        } else {
          return 0.616189f;
        }
      } else {
        return 1.718206f;
      }
    } else {
      if (f[6] <= 0.0000f) {
        if (f[2] <= 0.0400f) {
          return -0.855329f;
        } else {
          return 0.185355f;
        }
      } else {
        if (f[2] <= 0.0490f) {
          return 0.483168f;
        } else {
          return 1.571155f;
        }
      }
    }
  } else {
    if (f[2] <= 0.1855f) {
      if (f[2] <= 0.0490f) {
        if (f[1] <= 2.8800f) {
          return -0.723223f;
        } else {
          return -0.961874f;
        }
      } else {
        if (f[1] <= 3.1000f) {
          return 0.356261f;
        } else {
          return -0.696667f;
        }
      }
    } else {
      if (f[0] <= 3.6000f) {
        if (f[0] <= 2.6000f) {
          return 1.779843f;
        } else {
          return 0.959384f;
        }
      } else {
        if (f[6] <= 0.7500f) {
          return 0.244247f;
        } else {
          return -0.874952f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_5(const float f[10]) {
  if (f[0] <= 2.3000f) {
    if (f[0] <= 2.1000f) {
      if (f[6] <= 0.0000f) {
        if (f[2] <= 0.0000f) {
          return 1.155089f;
        } else {
          return 0.564449f;
        }
      } else {
        if (f[9] <= 0.0025f) {
          return 1.489219f;
        } else {
          return 1.058049f;
        }
      }
    } else {
      if (f[6] <= 0.0000f) {
        if (f[2] <= 0.0400f) {
          return -0.811402f;
        } else {
          return 0.158110f;
        }
      } else {
        if (f[2] <= 0.0490f) {
          return 0.401347f;
        } else {
          return 1.345056f;
        }
      }
    }
  } else {
    if (f[2] <= 0.1855f) {
      if (f[2] <= 0.0490f) {
        if (f[1] <= 2.8800f) {
          return -0.678162f;
        } else {
          return -0.927940f;
        }
      } else {
        if (f[1] <= 3.5000f) {
          return 0.149685f;
        } else {
          return -0.705686f;
        }
      }
    } else {
      if (f[8] <= 0.0000f) {
        if (f[9] <= 0.0050f) {
          return -0.587572f;
        } else {
          return 0.616307f;
        }
      } else {
        if (f[0] <= 2.9000f) {
          return 1.314536f;
        } else {
          return 0.525272f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_6(const float f[10]) {
  if (f[0] <= 2.3000f) {
    if (f[0] <= 2.1000f) {
      if (f[2] <= 0.0748f) {
        if (f[3] <= 0.0000f) {
          return 1.047254f;
        } else {
          return 0.430108f;
        }
      } else {
        return 1.415268f;
      }
    } else {
      if (f[2] <= 0.0490f) {
        if (f[2] <= 0.0000f) {
          return -0.768231f;
        } else {
          return 0.149058f;
        }
      } else {
        if (f[5] <= -0.2000f) {
          return 1.357433f;
        } else {
          return 0.758588f;
        }
      }
    }
  } else {
    if (f[2] <= 0.3970f) {
      if (f[2] <= 0.0490f) {
        if (f[1] <= 2.8800f) {
          return -0.633711f;
        } else {
          return -0.894534f;
        }
      } else {
        if (f[1] <= 3.4000f) {
          return 0.353041f;
        } else {
          return -0.615758f;
        }
      }
    } else {
      if (f[0] <= 3.6000f) {
        if (f[1] <= 4.5000f) {
          return 0.908127f;
        } else {
          return 1.588130f;
        }
      } else {
        if (f[6] <= 0.7500f) {
          return 0.640642f;
        } else {
          return -0.374099f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_7(const float f[10]) {
  if (f[0] <= 2.3000f) {
    if (f[0] <= 2.1000f) {
      if (f[2] <= 0.0748f) {
        if (f[3] <= 0.0000f) {
          return 0.930260f;
        } else {
          return 0.366797f;
        }
      } else {
        return 1.310136f;
      }
    } else {
      if (f[6] <= 0.0000f) {
        if (f[2] <= 0.0400f) {
          return -0.729297f;
        } else {
          return 0.081336f;
        }
      } else {
        if (f[5] <= -0.2000f) {
          return 1.222462f;
        } else {
          return 0.518455f;
        }
      }
    }
  } else {
    if (f[2] <= 0.1855f) {
      if (f[3] <= 0.0025f) {
        if (f[9] <= 0.0025f) {
          return -0.820130f;
        } else {
          return -0.133686f;
        }
      } else {
        if (f[1] <= 3.6600f) {
          return 0.060898f;
        } else {
          return -0.597345f;
        }
      }
    } else {
      if (f[0] <= 3.6000f) {
        if (f[0] <= 2.6000f) {
          return 1.250430f;
        } else {
          return 0.565463f;
        }
      } else {
        if (f[6] <= 0.7500f) {
          return 0.183510f;
        } else {
          return -0.779039f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_8(const float f[10]) {
  if (f[0] <= 2.6000f) {
    if (f[0] <= 2.1000f) {
      if (f[2] <= 0.0748f) {
        if (f[3] <= 0.0000f) {
          return 0.830962f;
        } else {
          return 0.313946f;
        }
      } else {
        return 1.225489f;
      }
    } else {
      if (f[2] <= 0.0490f) {
        if (f[6] <= 0.0000f) {
          return -0.641348f;
        } else {
          return 0.137934f;
        }
      } else {
        if (f[5] <= -0.2000f) {
          return 1.160583f;
        } else {
          return 0.584087f;
        }
      }
    }
  } else {
    if (f[2] <= 0.3970f) {
      if (f[3] <= 0.0050f) {
        if (f[9] <= 0.0050f) {
          return -0.768364f;
        } else {
          return 0.208875f;
        }
      } else {
        if (f[0] <= 3.8000f) {
          return 0.286676f;
        } else {
          return -0.454172f;
        }
      }
    } else {
      if (f[9] <= 0.0000f) {
        if (f[8] <= 0.0000f) {
          return -0.225776f;
        } else {
          return 0.508001f;
        }
      } else {
        if (f[3] <= 0.0050f) {
          return 1.314176f;
        } else {
          return 0.323128f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_9(const float f[10]) {
  if (f[0] <= 2.6000f) {
    if (f[0] <= 2.1000f) {
      if (f[2] <= 0.0748f) {
        if (f[5] <= -0.1000f) {
          return 0.141547f;
        } else {
          return 0.737907f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return 1.205864f;
        } else {
          return 0.789811f;
        }
      }
    } else {
      if (f[2] <= 0.0490f) {
        if (f[6] <= 0.0000f) {
          return -0.597858f;
        } else {
          return 0.117575f;
        }
      } else {
        if (f[5] <= -0.2000f) {
          return 1.045335f;
        } else {
          return 0.491774f;
        }
      }
    }
  } else {
    if (f[2] <= 0.3970f) {
      if (f[3] <= 0.0050f) {
        if (f[4] <= -0.2000f) {
          return 0.136804f;
        } else {
          return -0.734501f;
        }
      } else {
        if (f[0] <= 3.8000f) {
          return 0.240910f;
        } else {
          return -0.412860f;
        }
      }
    } else {
      if (f[9] <= 0.0000f) {
        if (f[8] <= 0.0000f) {
          return -0.199995f;
        } else {
          return 0.432457f;
        }
      } else {
        if (f[3] <= 0.0050f) {
          return 1.107837f;
        } else {
          return 0.274280f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_10(const float f[10]) {
  if (f[0] <= 2.3000f) {
    if (f[0] <= 2.1000f) {
      if (f[6] <= 0.0000f) {
        if (f[9] <= 0.0000f) {
          return 0.615801f;
        } else {
          return -0.041398f;
        }
      } else {
        if (f[9] <= 0.0025f) {
          return 1.041341f;
        } else {
          return 0.516554f;
        }
      }
    } else {
      if (f[2] <= 0.0400f) {
        if (f[6] <= 0.0000f) {
          return -0.609812f;
        } else {
          return 0.162040f;
        }
      } else {
        if (f[5] <= -0.2000f) {
          return 0.932565f;
        } else {
          return 0.302450f;
        }
      }
    }
  } else {
    if (f[2] <= 0.1166f) {
      if (f[2] <= 0.0000f) {
        if (f[0] <= 4.5000f) {
          return -0.884433f;
        } else {
          return -0.465328f;
        }
      } else {
        if (f[1] <= 2.8800f) {
          return -0.069159f;
        } else {
          return -0.572797f;
        }
      }
    } else {
      if (f[0] <= 3.6000f) {
        if (f[0] <= 2.6000f) {
          return 0.861505f;
        } else {
          return 0.338826f;
        }
      } else {
        if (f[6] <= 0.5000f) {
          return 0.067407f;
        } else {
          return -0.668580f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_11(const float f[10]) {
  if (f[0] <= 2.9000f) {
    if (f[0] <= 2.1000f) {
      if (f[2] <= 0.0748f) {
        if (f[3] <= 0.0000f) {
          return 0.601300f;
        } else {
          return 0.119457f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return 1.106902f;
        } else {
          return 0.684768f;
        }
      }
    } else {
      if (f[2] <= 0.0490f) {
        if (f[2] <= 0.0000f) {
          return -0.615548f;
        } else {
          return -0.116164f;
        }
      } else {
        if (f[4] <= -0.2000f) {
          return 0.952154f;
        } else {
          return 0.338960f;
        }
      }
    }
  } else {
    if (f[2] <= 0.3970f) {
      if (f[3] <= 0.0000f) {
        if (f[9] <= 0.0050f) {
          return -0.843714f;
        } else {
          return 0.069645f;
        }
      } else {
        if (f[2] <= 0.0980f) {
          return -0.478942f;
        } else {
          return -0.073088f;
        }
      }
    } else {
      if (f[6] <= 0.7500f) {
        if (f[3] <= 0.0075f) {
          return 0.994926f;
        } else {
          return 0.183614f;
        }
      } else {
        if (f[9] <= -0.0075f) {
          return 0.245900f;
        } else {
          return -0.414780f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_12(const float f[10]) {
  if (f[0] <= 2.6000f) {
    if (f[0] <= 2.1000f) {
      if (f[2] <= 0.0748f) {
        if (f[3] <= 0.0000f) {
          return 0.538812f;
        } else {
          return 0.103283f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return 1.063401f;
        } else {
          return 0.629546f;
        }
      }
    } else {
      if (f[2] <= 0.0748f) {
        if (f[6] <= 0.0000f) {
          return -0.495031f;
        } else {
          return 0.141936f;
        }
      } else {
        if (f[5] <= -0.2000f) {
          return 0.807173f;
        } else {
          return 0.335350f;
        }
      }
    }
  } else {
    if (f[2] <= 0.3970f) {
      if (f[3] <= 0.0000f) {
        if (f[9] <= 0.0025f) {
          return -0.772080f;
        } else {
          return 0.034753f;
        }
      } else {
        if (f[1] <= 3.1000f) {
          return 0.106545f;
        } else {
          return -0.316108f;
        }
      }
    } else {
      if (f[4] <= -0.2000f) {
        if (f[6] <= 0.5000f) {
          return 0.870004f;
        } else {
          return 0.272981f;
        }
      } else {
        if (f[5] <= 0.1000f) {
          return -0.672071f;
        } else {
          return 0.421961f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_13(const float f[10]) {
  if (f[0] <= 2.9000f) {
    if (f[0] <= 2.1000f) {
      if (f[2] <= 0.0748f) {
        if (f[3] <= -0.0025f) {
          return 0.030103f;
        } else {
          return 0.484951f;
        }
      } else {
        if (f[9] <= 0.0050f) {
          return 1.023960f;
        } else {
          return 0.578261f;
        }
      }
    } else {
      if (f[2] <= 0.0748f) {
        if (f[2] <= 0.0000f) {
          return -0.534498f;
        } else {
          return -0.072977f;
        }
      } else {
        if (f[4] <= -0.1000f) {
          return 0.738759f;
        } else {
          return 0.217099f;
        }
      }
    }
  } else {
    if (f[2] <= 0.1166f) {
      if (f[1] <= 4.3000f) {
        if (f[3] <= 0.0000f) {
          return -0.961759f;
        } else {
          return -0.454156f;
        }
      } else {
        if (f[1] <= 6.6400f) {
          return -0.415666f;
        } else {
          return 0.041017f;
        }
      }
    } else {
      if (f[6] <= 0.5000f) {
        if (f[5] <= -0.3000f) {
          return 0.994184f;
        } else {
          return 0.037298f;
        }
      } else {
        if (f[2] <= 0.3970f) {
          return -0.798529f;
        } else {
          return 0.046785f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_14(const float f[10]) {
  if (f[0] <= 2.3000f) {
    if (f[6] <= 0.2500f) {
      if (f[1] <= 2.1600f) {
        if (f[6] <= 0.0000f) {
          return 0.345400f;
        } else {
          return 0.773372f;
        }
      } else {
        if (f[2] <= 0.0000f) {
          return -0.440795f;
        } else {
          return 0.033726f;
        }
      }
    } else {
      if (f[0] <= 2.1000f) {
        if (f[9] <= 0.0000f) {
          return 0.981997f;
        } else {
          return 0.634243f;
        }
      } else {
        if (f[5] <= -0.2000f) {
          return 0.707321f;
        } else {
          return 0.365378f;
        }
      }
    }
  } else {
    if (f[2] <= 0.1166f) {
      if (f[2] <= 0.0000f) {
        if (f[0] <= 4.5000f) {
          return -0.776434f;
        } else {
          return -0.247247f;
        }
      } else {
        if (f[1] <= 6.6400f) {
          return -0.385593f;
        } else {
          return 0.167758f;
        }
      }
    } else {
      if (f[0] <= 3.6000f) {
        if (f[1] <= 4.5000f) {
          return 0.277513f;
        } else {
          return 0.934329f;
        }
      } else {
        if (f[6] <= 0.5000f) {
          return 0.033737f;
        } else {
          return -0.556063f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_15(const float f[10]) {
  if (f[0] <= 2.9000f) {
    if (f[5] <= -0.2000f) {
      if (f[5] <= -0.3000f) {
        if (f[9] <= 0.0050f) {
          return 0.838578f;
        } else {
          return 0.490194f;
        }
      } else {
        if (f[1] <= 2.4600f) {
          return 0.800069f;
        } else {
          return 0.232765f;
        }
      }
    } else {
      if (f[0] <= 2.1000f) {
        if (f[6] <= 0.0000f) {
          return 0.314582f;
        } else {
          return 0.601006f;
        }
      } else {
        if (f[2] <= 0.0000f) {
          return -0.441601f;
        } else {
          return 0.050648f;
        }
      }
    }
  } else {
    if (f[2] <= 0.0980f) {
      if (f[1] <= 4.3000f) {
        if (f[3] <= 0.0000f) {
          return -0.948753f;
        } else {
          return -0.489290f;
        }
      } else {
        if (f[1] <= 6.6400f) {
          return -0.321710f;
        } else {
          return 0.167238f;
        }
      }
    } else {
      if (f[6] <= 0.5000f) {
        if (f[4] <= -0.2000f) {
          return 0.754112f;
        } else {
          return -0.005109f;
        }
      } else {
        if (f[9] <= -0.0075f) {
          return 0.219686f;
        } else {
          return -0.640573f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_16(const float f[10]) {
  if (f[0] <= 2.9000f) {
    if (f[5] <= -0.2000f) {
      if (f[4] <= -0.1000f) {
        if (f[2] <= 0.2449f) {
          return 0.394547f;
        } else {
          return 0.734314f;
        }
      } else {
        if (f[0] <= 2.6000f) {
          return 0.547504f;
        } else {
          return -0.364449f;
        }
      }
    } else {
      if (f[1] <= 2.1600f) {
        if (f[6] <= 0.0000f) {
          return 0.265625f;
        } else {
          return 0.690602f;
        }
      } else {
        if (f[2] <= 0.0000f) {
          return -0.404236f;
        } else {
          return 0.031846f;
        }
      }
    }
  } else {
    if (f[2] <= 0.3970f) {
      if (f[3] <= 0.0000f) {
        if (f[9] <= 0.0025f) {
          return -0.728140f;
        } else {
          return -0.021267f;
        }
      } else {
        if (f[1] <= 4.7400f) {
          return -0.024207f;
        } else {
          return -0.356626f;
        }
      }
    } else {
      if (f[9] <= 0.0000f) {
        if (f[4] <= 0.1000f) {
          return -0.084026f;
        } else {
          return 0.290360f;
        }
      } else {
        if (f[3] <= 0.0075f) {
          return 0.798184f;
        } else {
          return 0.096997f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_17(const float f[10]) {
  if (f[0] <= 2.9000f) {
    if (f[5] <= -0.2000f) {
      if (f[5] <= -0.3000f) {
        if (f[9] <= 0.0050f) {
          return 0.719984f;
        } else {
          return 0.378380f;
        }
      } else {
        if (f[1] <= 2.4600f) {
          return 0.715997f;
        } else {
          return 0.151280f;
        }
      }
    } else {
      if (f[1] <= 2.1600f) {
        if (f[6] <= 0.0000f) {
          return 0.232714f;
        } else {
          return 0.633964f;
        }
      } else {
        if (f[2] <= 0.0490f) {
          return -0.212073f;
        } else {
          return 0.145644f;
        }
      }
    }
  } else {
    if (f[2] <= 0.0490f) {
      if (f[1] <= 4.3000f) {
        if (f[3] <= 0.0000f) {
          return -0.932689f;
        } else {
          return -0.462776f;
        }
      } else {
        if (f[1] <= 4.7400f) {
          return 0.181107f;
        } else {
          return -0.312092f;
        }
      }
    } else {
      if (f[9] <= 0.0025f) {
        if (f[5] <= 0.1000f) {
          return -0.459633f;
        } else {
          return 0.025986f;
        }
      } else {
        if (f[6] <= 0.2500f) {
          return 0.475743f;
        } else {
          return -0.105556f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_18(const float f[10]) {
  if (f[0] <= 2.6000f) {
    if (f[6] <= 0.0000f) {
      if (f[0] <= 2.1000f) {
        if (f[2] <= 0.0400f) {
          return 0.241280f;
        } else {
          return -0.261872f;
        }
      } else {
        if (f[1] <= 2.4600f) {
          return -0.349455f;
        } else {
          return 0.159393f;
        }
      }
    } else {
      if (f[3] <= 0.0025f) {
        if (f[2] <= 0.1414f) {
          return 0.236400f;
        } else {
          return 0.560674f;
        }
      } else {
        return 1.084490f;
      }
    }
  } else {
    if (f[4] <= -0.2000f) {
      if (f[6] <= 0.2500f) {
        if (f[3] <= 0.0075f) {
          return 1.445387f;
        } else {
          return 0.119224f;
        }
      } else {
        if (f[0] <= 4.1000f) {
          return 0.289494f;
        } else {
          return -0.264109f;
        }
      }
    } else {
      if (f[5] <= 0.0000f) {
        if (f[3] <= 0.0000f) {
          return -0.606038f;
        } else {
          return -0.134955f;
        }
      } else {
        if (f[1] <= 4.7400f) {
          return 0.083076f;
        } else {
          return -0.258740f;
        }
      }
    }
  }
}
static inline float edge_ml_v8_freeze_tree_19(const float f[10]) {
  if (f[0] <= 2.3000f) {
    if (f[6] <= 0.2500f) {
      if (f[3] <= -0.0025f) {
        if (f[1] <= 2.1600f) {
          return -0.369197f;
        } else {
          return -0.234767f;
        }
      } else {
        if (f[6] <= 0.0000f) {
          return 0.137367f;
        } else {
          return 0.548126f;
        }
      }
    } else {
      if (f[0] <= 2.1000f) {
        if (f[9] <= 0.0000f) {
          return 0.858957f;
        } else {
          return 0.430616f;
        }
      } else {
        if (f[3] <= -0.0175f) {
          return 0.603261f;
        } else {
          return 0.266892f;
        }
      }
    }
  } else {
    if (f[2] <= 0.0490f) {
      if (f[1] <= 4.3000f) {
        if (f[1] <= 2.8800f) {
          return -0.179820f;
        } else {
          return -0.719893f;
        }
      } else {
        if (f[1] <= 4.7400f) {
          return 0.200923f;
        } else {
          return -0.241699f;
        }
      }
    } else {
      if (f[9] <= 0.0025f) {
        if (f[9] <= -0.0075f) {
          return 0.188100f;
        } else {
          return -0.209580f;
        }
      } else {
        if (f[3] <= 0.0050f) {
          return 0.561353f;
        } else {
          return 0.047161f;
        }
      }
    }
  }
}

static inline float edge_ml_v8_freeze_probability(const float f[10]) {
  for (int i = 0; i < 10; ++i) { if (!isfinite(f[i])) return 0.0f; }
  float raw = -1.555918f;
  raw += 0.1400f * edge_ml_v8_freeze_tree_0(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_1(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_2(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_3(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_4(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_5(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_6(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_7(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_8(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_9(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_10(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_11(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_12(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_13(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_14(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_15(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_16(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_17(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_18(f);
  raw += 0.1400f * edge_ml_v8_freeze_tree_19(f);
  return edge_ml_v8_sigmoid(raw);
}

#endif  // EDGE_ML_MODEL_V8_H
