#include"modelLoader.hpp"

namespace{
    //local use functions------
    std::string extractfilename(const std::string& filePath){
        std::filesystem::path  fullPath(filePath);

        //obtaining the file name with extension
        std::string outPut=fullPath.filename().string();
        return outPut;
    }

    //texture loading function

    std::unique_ptr<Texture_Image> uploadPixels(VkDevice device,VkPhysicalDevice physical_device,CommandBuffer& handle,VkQueue queue,CreateImage& uploader,VkFormat format,uint32_t width,uint32_t height,void* pixels){

        StaggingBuffer buffer(device,physical_device,pixels,static_cast<VkDeviceSize>(width*height*4));
        std::unique_ptr<Texture_Image> texture=std::make_unique<Texture_Image>(device,physical_device,width,height,format);
        uploader.UploadFromBuffer(texture->get_image(),handle,queue,buffer.getBuffer(),*texture);

        return texture;

    }




}//namespace

void GltfModel::LoadFallbackTextures(CommandBuffer cmdHandle,VkQueue queue,CreateImage image_creator){
    glm::vec4 fallbackTexture={0.1f,0.8f,1.0f,0.5f}; //1x1 texture
    glm::vec4 fallbackNormal={0.0f,0.0f,1.0f,0.0f} ; //should face the camera

    m_model_white_albedo_texture=uploadPixels(m_device,m_physicalDevice,cmdHandle,queue,image_creator,VK_FORMAT_R8G8B8A8_SRGB,1,1,&fallbackTexture);
    m_model_normal_texture=uploadPixels(m_device,m_physicalDevice,cmdHandle,queue,image_creator,VK_FORMAT_R8G8B8A8_UNORM,1,1,&fallbackNormal);



}

GltfModel::GltfModel(VkDevice device,VkPhysicalDevice physicalDevice,const std::string& filePath,CommandBuffer cmdHandle,VkQueue queue):m_device(device),m_physicalDevice(physicalDevice){
    model = std::make_unique<tinygltf::Model>();
    loader=std::make_unique<tinygltf::TinyGLTF>();
    CreateImage image_creator;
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

