#include"modelLoader.hpp"

namespace{
    //local use functions------
    std::string extractfilename(const std::string& filePath){
        std::filesystem::path  fullPath(filePath);

        //obtaining the file name with extension
        std::string outPut=fullPath.filename().string();
        return outPut;
    }


}

GltfModel::GltfModel(VkDevice device,VkPhysicalDevice physicalDevice,const std::string& filePath):m_device(device),m_physicalDevice(physicalDevice){
    model = std::make_unique<tinygltf::Model>();
    loader=std::make_unique<tinygltf::TinyGLTF>();
    //we need to account for the both gltf and the glb models
    std::string file=extractfilename(filePath);
    //get it extension
    std::filesystem::path Extension(file);
    if(Extension.extension()==".glb"){
        loaded=loader->LoadBinaryFromFile(model.get(),&err,&warn,filePath);    
    }
    else if(Extension.extension()==".gltf"){
        loaded=loader->LoadASCIIFromFile(model.get(),&err,&warn,filePath);
    }
    else{
        throw std::runtime_error("An invalid file type is submitted");
    }

    if(loaded==false){
        throw std::runtime_error("the tinyglf models coudn't be loaded");
    }
    std::cout<<"[GLTF_Model] loaded is "<<file<<"total no of meshes in the model is "<<model->meshes.size()<<" total no of textures in the model loaded is "<<model->images.size()<<std::endl;


}

GltfModel::~GltfModel(){

}