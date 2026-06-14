import uproot
import pandas as pd

# Đọc file mapping tên bar
mapping = []
with open("bar_mapping.txt") as f:
    for line in f:
        if line.startswith("#") or not line.strip():
            continue
        name = line.split("(")[0].strip()
        mapping.append(name)

# Đọc file ROOT
file = uproot.open("Tomo_chan.root")
ntuple = file["edep"]

# Đọc toàn bộ dữ liệu thành DataFrame
arr = ntuple.arrays(library="pd")
df = pd.DataFrame(arr)

# Đổi tên cột năng lượng theo mapping
old_energy_cols = [f"bar{str(i).zfill(2)}" for i in range(30)]
rename_dict = {old: new for old, new in zip(old_energy_cols, mapping)}
df = df.rename(columns=rename_dict)

# In 5 dòng đầu tiên
print(df.head())

# Xuất ra CSV với tên cột mapping
# df.to_csv("tomo_data_named.csv", index=False)
